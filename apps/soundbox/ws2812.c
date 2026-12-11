/*******************************************************************************
 * 文件名称：ws2812.c
 * 功能描述：WS2812B 单总线灯带驱动（用硬件 SPI 的 DO 引脚模拟单总线波形）
 * 硬件连接：主控 SPI1 的 DO 引脚 -> IO_PORTB_03 -> 灯带 DIN
 * 编码方式：每个 WS2812 逻辑位用 4 个 SPI 位表示（单线归零码 RZ）
 *           逻辑 1 -> 1100b（高电平 2 个 SPI 位 + 低电平 2 个 SPI 位）
 *           逻辑 0 -> 1000b（高电平 1 个 SPI 位 + 低电平 3 个 SPI 位）
 * 时序参数：SPI 时钟 3MHz，每个 SPI 位 333.33ns；3M/4位 = 750kbps，
 *           接近 WS2812 手册标称数据率 800Kbps，且四项时序全部落在手册容差内：
 *           逻辑 0：T0H≈333ns（手册 220~380）+ T0L≈1000ns（手册 580~1000）
 *           逻辑 1：T1H≈667ns（手册 580~1000）+ T1L≈667ns（手册 580~1000）
 *           每帧发完保持低电平 ≥280us（本驱动用 300us）作为帧复位锁存
 *           （2.4MHz/3位编码下 T0H=417ns 超出手册上限 380ns，0 码被误判成 1，
 *            导致红显白/绿显黄等颜色错乱；必须提到 3MHz/4位才能把 T0H 压到 380ns 以下）
 * 分频策略：本工程 DVFS 会换档（boot 实际 192MHz，空闲降到 24MHz）。
 *           3MHz 在 192M(÷64) 与 24M(÷8) 下均整除，Ts 恒为 333.33ns 零漂移；
 *           其余频点分频取整误差 <2%，在 WS2812 ±15% 容差内。
 *           只在 sys 频率变化时才刷一次分频寄存器（必须重设，否则降频后波特率
 *           会跌到 375kHz 导致颜色错乱）；频率稳定时不碰寄存器，避免帧前毛刺。
 * 注意事项：
 *   1. 本模块使用阻塞式 SPI 发送，调用 ws2812_set_all() 期间会占用约 0.78ms
 *      （15灯×12字节=180字节@3MHz=480us DMA + 300us 复位），
 *      禁止在中断、定时器回调等实时性要求高的上下文调用；
 *   2. SPI 配置统一在 device_config.c 中生成，本文件只读取，不修改 const 配置表，
 *      否则会触发 Flash 写异常；
 *   3. WS2812 数据顺序为 GRB（不是 RGB），每字节高位先发。
 ******************************************************************************/

#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".ws2812.data.bss")          // 未初始化全局变量放入 .ws2812.data.bss 段，便于按模块统计 RAM 占用
#pragma data_seg(".ws2812.data")             // 已初始化全局变量放入 .ws2812.data 段
#pragma const_seg(".ws2812.text.const")      // 常量放入 .ws2812.text.const 段，通常驻留 Flash
#pragma code_seg(".ws2812.text")             // 代码放入 .ws2812.text 段，便于定位本模块代码体积
#endif

#include "system/includes.h"   // 提供 u8/s8/u32 等基础类型及 printf 声明
#include "clock.h"             // 提供 udelay() 微秒级延时
#include "spi.h"               // 提供 spi_open()/spi_dma_send()/get_hw_spi_config()
#include "init.h"              // 提供 late_initcall() 初始化注册机制
#include "app_config.h"        // 提供 TCFG_WS2812_* 配置宏
#include "ws2812.h"            // 本模块对外接口声明

#if TCFG_WS2812_ENABLE

/* 每颗灯珠 24bit 颜色（G/R/B 各 8bit），每 bit 编码成 4 个 SPI 位，共 96 个 SPI 位 = 12 字节 */
#define WS2812_BITS_PER_LED      (24 * 4)
/* 整条灯带需要的 SPI 字节数：总位数向上取整到字节，编译期即可确定，无需动态分配 */
#define WS2812_SPI_BYTES         ((TCFG_WS2812_LED_NUM * WS2812_BITS_PER_LED + 7) / 8)

static u8 ws2812_tx_buf[WS2812_SPI_BYTES] __attribute__((aligned(4))); // SPI 发送缓存，4 字节对齐，兼容 DMA/字访问
static u8 ws2812_inited;                                               // 初始化标志：0=未初始化，1=SPI 已成功打开
static u32 ws2812_last_sys_clk;                                        // 上一次刷新 SPI 分频时的 sys 时钟频率；0 表示尚未刷过分频，用于判断 DVFS 是否换档

/**
 * @brief  将一个 WS2812 逻辑位编码成 4 个 SPI 位，按高位先发写入发送缓存
 * @param  bit_idx 当前 SPI 位下标（指针传入，每次写入后自动后移 4 位）
 * @param  one     1：编码为逻辑 1（1100b）；0：编码为逻辑 0（1000b）
 * @return 无
 * @note   调用前必须保证 ws2812_tx_buf 已整体清零，本函数只负责置 1、不负责清 0；
 * @note   4 位编码下 3MHz SPI = 750kbps，T0H=333ns/T1H=667ns/T0L=1000ns/T1L=667ns
 *         全部落在 WS2812 手册容差内（2.4MHz/3位时 T0H 超上限会偏色）；
 * @note   不做越界判断，因为发送缓存大小由 TCFG_WS2812_LED_NUM 在编译期精确计算。
 */
static void ws2812_pack_bit(u32 *bit_idx, u8 one)
{
    u8 code = one ? 0xC : 0x8;   // 逻辑 1 对应 1100b(0xC)，逻辑 0 对应 1000b(0x8)；@3MHz 得 T1H≈667ns/T1L≈667ns

    for (s8 i = 3; i >= 0; i--) {                                   // 从最高位开始依次写 4 个 SPI 位（SPI 配置为 MSB 先发）
        if (code & BIT(i)) {                                        // 当前位为 1 才置位；为 0 时保持缓存中原有的 0 值
            ws2812_tx_buf[*bit_idx >> 3] |= 0x80 >> (*bit_idx & 0x7);// 字节下标=bit/8，位屏蔽字=0x80>>(bit%8)
        }
        (*bit_idx)++;                                               // 处理完一个 SPI 位，下标后移一位
    }
}

/**
 * @brief  初始化 WS2812 灯带使用的硬件 SPI
 * @param  无
 * @return 0：成功；-1：失败（取配置失败或 spi_open 失败）
 * @note   调用时机：开机初始化（late_initcall）或业务层首次点灯前调用；
 * @note   风险：重复调用会重复执行 spi_open()，如需重新初始化，先确认驱动允许重入，
 *         并把 ws2812_inited 清零，避免状态与实际硬件不一致。
 */
int ws2812_init(void)
{
    if (ws2812_inited) {                                                    // 已初始化过则直接返回，防止重复 spi_open
        return 0;                                                           // 幂等处理，允许多个模块各自调用初始化
    }

    struct spi_platform_data *cfg = get_hw_spi_config(TCFG_WS2812_SPI_DEV); // 取 device_config.c 中 SPI1 的编译期只读配置
    if (!cfg) {                                                             // 取不到配置说明 SPI 设备号越界或未注册
        printf("[ws2812] get spi%d config fail\n", TCFG_WS2812_SPI_DEV);    // 打印失败原因，便于串口定位
        return -1;                                                          // 返回失败，调用方不再继续点灯
    }

    /* 配置已在 device_config.c 中生成，此处只读并交给 SPI 驱动，禁止修改 const 配置表 */
    int ret = spi_open(TCFG_WS2812_SPI_DEV, cfg);                           // 按配置打开 SPI1：主机模式、3MHz、MSB 先发
    if (ret) {                                                              // 非 0 表示驱动打开失败
        printf("[ws2812] spi%d open fail(%d)\n", TCFG_WS2812_SPI_DEV, ret); // 打印错误码，便于判断引脚或参数问题
        return -1;                                                          // 返回失败
    }

    ws2812_inited = 1;                                                      // 标记初始化完成，后续 set_all 才允许发送
    ws2812_last_sys_clk = clk_get("sys");                                   // 记录当前 sys 频率，flush 中据此判断是否需要重设分频
    printf("[ws2812] spi%d open ok, baud=%d\n",
           TCFG_WS2812_SPI_DEV, (int)spi_get_baud(TCFG_WS2812_SPI_DEV));     // 打印实际波特率，用于确认3MHz分频是否精确
    return 0;                                                               // 初始化成功
}

/**
 * @brief  所有灯珠显示同一种颜色
 * @param  r 红色分量 0~255
 * @param  g 绿色分量 0~255
 * @param  b 蓝色分量 0~255
 * @return 无
 * @note   调用时机：业务层灯效控制，必须在 ws2812_init() 成功之后调用；
 * @note   风险：本函数为阻塞发送，整条灯带约 0.78ms（180 字节@3MHz DMA=480us + 300us 复位延时），
 *         禁止在中断、定时器回调等实时性要求高的上下文调用。
 */
/**
 * @brief  把一颗灯珠的 GRB 24bit 按 4 位编码写入发送缓存
 * @param  bit_idx 当前 SPI 位下标（指针传入，函数返回后已后移 96 位）
 * @param  r/g/b   该灯珠的颜色分量 0~255
 * @return 无
 * @note   调用前必须保证缓存已整体清零
 */
static void ws2812_pack_led(u32 *bit_idx, u8 r, u8 g, u8 b)
{
    u8 grb[3] = {g, r, b};                                         // WS2812 要求 GRB 顺序
    for (u8 c = 0; c < 3; c++) {                                   // 依次处理 G、R、B 三个字节
        for (s8 i = 7; i >= 0; i--) {                              // 每字节从 bit7 到 bit0 高位先发
            ws2812_pack_bit(bit_idx, (grb[c] >> i) & 0x1);         // 取出第 i 位，编码成 3 个 SPI 位
        }
    }
}

/**
 * @brief  把整帧缓存发出去，并保持复位低电平
 * @param  无
 * @return 无
 * @note   DVFS 换档时 HSB 频率变化，SPI 分频不会自动跟随，位宽会漂移；
 *         但每帧都调 spi_set_baud 会重配分频寄存器，在 DO(PB3) 上产生帧前毛刺，
 *         被第一颗灯珠当成有效数据吃掉，表现为整体后移一颗。
 *         因此只在 sys 频率与上一次不同时才刷一次分频，频率稳定时绝不触碰寄存器。
 * @note   udelay(300) 为忙等，会占满 CPU 300us，禁止在中断中调用。
 */
static void ws2812_flush(void)
{
    u32 cur_sys_clk = clk_get("sys");                                 // 读当前系统时钟频率，判断 DVFS 是否换档
    if (cur_sys_clk != ws2812_last_sys_clk) {                         // 仅当 sys 频率真的变化时才重配 SPI 分频
        spi_set_baud(TCFG_WS2812_SPI_DEV, TCFG_WS2812_SPI_BAUD);      // 按当前时钟重算分频，尽量锁定目标波特率
        ws2812_last_sys_clk = cur_sys_clk;                            // 记录本次分频对应的时钟，供下次对比
    }
    /* 帧前补 1 字节 0x00：让 DO 先输出一段纯低电平（8bit×333ns≈2.66us 无高脉冲），
       吸收 SPI 外设启动瞬间 DO 的初始电平跳变毛刺。WS2812 靠高脉冲宽度判定位，
       纯低电平不计数为逻辑位，因此不会造成数据后移，却能让首灯进入干净的复位等待态，
       避免启动毛刺被首灯当成有效数据吃掉、导致整帧后移一颗（首灯不亮）。 */
    spi_send_byte(TCFG_WS2812_SPI_DEV, 0x00);                         // 帧前补低电平
    spi_dma_send(TCFG_WS2812_SPI_DEV, ws2812_tx_buf, sizeof(ws2812_tx_buf)); // 阻塞发送整帧（分频稳定时不重配，无双帧毛刺）
    /* 帧后补 1 字节 0x00：强制 DO 以低电平结束。否则 DO 会停在最后一颗 B 的 bit0 电平上，
       若该位为 1，DO 将保持高电平 300us，不构成 WS2812 要求的 ≥280us 复位低电平，
       下一帧起始相位错乱。补 0x00 后 DO 可靠拉低，再配合 udelay(300) 形成稳定复位。 */
    spi_send_byte(TCFG_WS2812_SPI_DEV, 0x00);                         // 帧后补低电平，确保总线以低电平结束
    udelay(300);                                                      // 保持 ≥280us 低电平，让灯珠锁存数据
}

void ws2812_set_all(u8 r, u8 g, u8 b)
{
    if (!ws2812_inited) {                                          // 未初始化直接返回
        return;
    }

    memset(ws2812_tx_buf, 0, sizeof(ws2812_tx_buf));                // 清空缓存（pack_bit 只置 1 不清 0）
    u32 bit_idx = 0;                                               // 从头开始写
    for (u32 led = 0; led < TCFG_WS2812_LED_NUM; led++) {          // 逐颗灯珠填同样的颜色
        ws2812_pack_led(&bit_idx, r, g, b);                        // 编码一颗灯珠的 24bit
    }
    ws2812_flush();                                                // 整帧发送
}

void ws2812_set_one(u8 index, u8 r, u8 g, u8 b)
{
    if (!ws2812_inited || index >= TCFG_WS2812_LED_NUM) {          // 未初始化或下标越界直接返回
        return;
    }

    /*
     * 全帧重打包：目标灯珠写指定颜色，其余灯珠写 (0,0,0)。
     * 逐颗 pack_led 写 0 码，保证其余灯珠收到有效 0 码（1000b）而非持续低电平，
     * 避免灯带中途出现异常锁存；位宽无关、可证正确，保持与 set_all 一致的编码路径。
     */
    memset(ws2812_tx_buf, 0, sizeof(ws2812_tx_buf));               // 先整体清零，pack_bit 只置 1 不清 0
    u32 bit_idx = 0;                                               // 从第 0 颗开始顺序编码，保证每颗 24bit 位对齐
    for (u32 led = 0; led < TCFG_WS2812_LED_NUM; led++) {          // 逐颗灯珠编码，保证每颗 24bit 对齐
        if (led == index) {
            ws2812_pack_led(&bit_idx, r, g, b);                    // 目标灯珠写指定颜色
        } else {
            ws2812_pack_led(&bit_idx, 0, 0, 0);                    // 其余灯珠写有效 0 码，真正熄灭
        }
    }
    ws2812_flush();                                                // 整帧发送
}

/**
 * @brief  整帧渲染：按灯珠顺序写入各自 RGB，支持每颗灯不同颜色
 * @param  rgb     RGB 数组首地址，每灯 3 字节 (r,g,b)，共 led_num*3 字节；传 NULL 视为全灭
 * @param  led_num 本帧要渲染的灯珠数，应 ≤ TCFG_WS2812_LED_NUM；超出部分截断，不足部分熄灭
 * @return 无
 * @note   调用方负责提供数组（静态全局/栈均可），驱动内部只读不持有，调用返回后即可释放或复用；
 * @note   数据顺序为 RGB，驱动内部自动转换为 WS2812 要求的 GRB 顺序，每灯高位先发；
 * @note   这是 FFT 频谱可视化的数据输入接口：FFT 算好 15 颗灯各自颜色后填入数组调用即可，
 *         无需改动驱动；也可用于任意逐灯灯效（流水、渐变、频谱柱状图等）；
 * @note   阻塞发送约 0.8ms（180 字节@3MHz DMA + 帧前后补低 + 300us 复位），禁止在中断上下文调用。
 */
void ws2812_set_frame(const u8 *rgb, u32 led_num)
{
    if (!ws2812_inited) {                                          // 未初始化直接返回
        return;
    }
    if (led_num > TCFG_WS2812_LED_NUM) {                           // 超出灯带物理长度则截断，防止越界读 rgb 数组
        led_num = TCFG_WS2812_LED_NUM;
    }

    memset(ws2812_tx_buf, 0, sizeof(ws2812_tx_buf));               // 整体清零，pack_bit 只置 1 不清 0
    u32 bit_idx = 0;                                               // 从第 0 颗开始顺序编码，保证每颗 24bit 位对齐
    for (u32 led = 0; led < TCFG_WS2812_LED_NUM; led++) {          // 逐颗编码整条灯带（固定长度，位对齐不漂移）
        if (led < led_num && rgb) {                                // 前 led_num 颗从数组取色，其余（或 rgb 为 NULL）熄灭
            u8 r = rgb[led * 3 + 0];                               // 第 led 颗的红色分量
            u8 g = rgb[led * 3 + 1];                               // 第 led 颗的绿色分量
            u8 b = rgb[led * 3 + 2];                               // 第 led 颗的蓝色分量
            ws2812_pack_led(&bit_idx, r, g, b);                    // 编码该灯珠 24bit（pack_led 内部转 GRB）
        } else {
            ws2812_pack_led(&bit_idx, 0, 0, 0);                    // 其余灯珠写有效 0 码，真正熄灭
        }
    }
    ws2812_flush();                                                // 整帧发送（含帧前/帧后补低电平，吸收毛刺+保证复位）
}

/**
 * @brief  查询灯带驱动是否初始化完成
 * @param  无
 * @return 1：已初始化，可安全调用 ws2812_set_all()；0：未初始化
 * @note   供其他模块在周期任务中判断驱动状态，避免操作未打开的 SPI
 */
u8 ws2812_is_ready(void)
{
    return ws2812_inited;                              // 直接返回初始化标志
}

/**
 * @brief  获取当前 SPI 实际配置的波特率
 * @param  无
 * @return SPI1 当前波特率（Hz）
 * @note   用于联调时确认系统降频后波特率是否仍为 3MHz
 */
u32 ws2812_get_spi_baud(void)
{
    return spi_get_baud(TCFG_WS2812_SPI_DEV);          // 读取驱动内部记录的当前波特率
}

#if TCFG_WS2812_BOOT_TEST_EN
/**
 * @brief  开机点亮测试：初始化后全部显示暗白色，用于确认 PB3 接线和时序
 * @param  无
 * @return 恒返回 0，避免 late_initcall 调用链因返回值异常
 * @note   调用时机：late_initcall 阶段，系统初始化完成后自动执行；
 * @note   风险：灯珠较多时全亮电流较大，测试亮度取 0x20 控制电流，
 *         量产时把 TCFG_WS2812_BOOT_TEST_EN 置 0 关闭测试。
 */
static int ws2812_boot_test(void)
{
    if (ws2812_init()) {                                            // SPI 初始化失败则直接退出，不打印成功日志、不点灯
        return 0;
    }

    printf("[ws2812] init ok, led_num=%d\n", TCFG_WS2812_LED_NUM);   // 打印初始化结果，显示在调试串口（PA7，2Mbps）
    ws2812_set_all(0x20, 0x20, 0x20);                               // 全部显示暗白色（R=G=B=0x20），便于观察 15 颗灯是否都亮
    return 0;
}

late_initcall(ws2812_boot_test);   // 注册到 late_initcall 链表，系统初始化完成后自动调用
#endif /* TCFG_WS2812_BOOT_TEST_EN */

#endif /* TCFG_WS2812_ENABLE */
