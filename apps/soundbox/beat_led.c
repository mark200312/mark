/*******************************************************************************
 * 文件名称：beat_led.c
 * 功能描述：拾音律动灯效渲染（方案 B：全灯同色混合）
 * 设计说明：
 *   1. 输入为低/中/高三个频段的归一化能量（0~255）和节拍标志；
 *   2. 颜色混合：把低频映射到 R、中频映射到 G、高频映射到 B，
 *      再按最大分量归一到 255，保证任何时刻色相饱和度最高、颜色不发灰；
 *   3. 节拍表现：节拍命中时亮度冲到峰值，之后逐帧指数衰减，形成"脉冲"感；
 *   4. 平滑处理：颜色做一阶低通，避免 FFT 帧间抖动导致灯闪；
 *   5. 本模块只做灯效，不含 FFT/节拍检测，后续由音频分析模块调用 update 接口。
 * 注意事项：
 *   - beat_led_update() 内部会阻塞发送 WS2812 数据（约 0.8ms），禁止在中断中调用；
 *   - 无音频输入的演示模式仅用于验证灯效，联调完成后把 TCFG_BEAT_LED_DEMO_EN 置 0。
 ******************************************************************************/

#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".beat_led.data.bss")        // 本模块未初始化全局变量独立分段，便于统计 RAM
#pragma data_seg(".beat_led.data")           // 本模块已初始化全局变量独立分段
#pragma const_seg(".beat_led.text.const")    // 本模块常量放入 Flash 常量段
#pragma code_seg(".beat_led.text")           // 本模块代码独立分段，便于定位代码体积
#endif

#include "system/includes.h"                  // 基础类型、printf、task_create/os_time_dly 等系统接口
#include "init.h"                             // late_initcall() 初始化注册
#include "app_config.h"                       // TCFG_BEAT_LED_* / TCFG_WS2812_* 配置宏
#include "ws2812.h"                           // WS2812 灯带驱动接口
#include "beat_led.h"                         // 本模块对外接口
#if (!TCFG_BEAT_LED_DEMO_EN) && TCFG_APP_BT_EN
#include "tws_a2dp_play.h"                    // 查询 A2DP 播放状态，用于空闲时关灯省电
#endif

#if TCFG_BEAT_LED_ENABLE

/* 灯效内部状态：当前平滑后的颜色分量，范围 0~255 */
static u8 beat_cur_r;                         // 当前红色分量（已平滑）
static u8 beat_cur_g;                         // 当前绿色分量（已平滑）
static u8 beat_cur_b;                         // 当前蓝色分量（已平滑）

/* 节拍亮度包络：0=无节拍，255=刚命中节拍，之后逐帧衰减 */
static u8 beat_pulse;

/* 本帧实际输出到灯带的 RGB（已乘亮度），用于串口日志与肉眼现象逐帧对照 */
static u8 beat_out_r;
static u8 beat_out_g;
static u8 beat_out_b;

#if TCFG_BEAT_LED_DEMO_EN
static void beat_led_task(void *priv);         // 灯效任务前置声明，供 beat_led_init 创建任务使用
#endif

/**
 * @brief  一阶低通平滑，让颜色变化不突变
 * @param  cur    当前值 0~255
 * @param  target 目标值 0~255
 * @return 平滑后的值 0~255
 * @note   平滑系数越大跟随越快，越小越柔和，由 TCFG_BEAT_LED_COLOR_SMOOTH 决定
 */
static u8 beat_led_smooth(u8 cur, u8 target)
{
    s16 diff = (s16)target - (s16)cur;                              // 计算与目标的差值，可能为负
    return (u8)((s16)cur + diff * TCFG_BEAT_LED_COLOR_SMOOTH / 100);// 按比例向目标逼近
}

/**
 * @brief  初始化灯效模块（含 WS2812 驱动初始化）
 * @param  无
 * @return 0：初始化完成（即使灯带失败也返回 0，避免中断初始化链）；-1：灯带初始化失败
 * @note   调用时机：late_initcall 阶段自动执行，也可由业务层显式调用；
 * @note   若 WS2812 初始化失败则返回 -1，模块保持熄灭状态。
 */
int beat_led_init(void)
{
    if (ws2812_init()) {                                          // 初始化灯带驱动，失败则不再继续
        printf("[beat_led] ws2812 init fail\n");                  // 打印失败原因，便于串口定位
        return -1;                                                // 返回失败，调用方可知灯效不可用
    }

    beat_led_reset();                                             // 清空颜色与节拍包络，保证从熄灯状态开始
    printf("[beat_led] init ok, fps=%d\n", TCFG_BEAT_LED_FPS);    // 打印初始化结果与帧率

#if TCFG_BEAT_LED_DEMO_EN
    /*
     * 演示模式：使用独立任务而不是在主任务(app_core)里挂 sys_timer_add。
     * 原因：
     *   1. sys_timer_add 的回调运行在“调用 add 的那个线程”里（见 interface/system/timer.h），
     *      app_core 同时承担按键、模式切换、UI 消息分发，点灯阻塞会拖慢整条事件链；
     *   2. 后续 M2 要接入 FFT(1024点) + 噪声门 + 节拍检测，
     *      定点库估算单帧 0.3~1ms，叠加 0.78ms 点灯后接近/超过 2ms 回调上限，
     *      放主任务会挤占按键与模式切换的处理时间；
     *   3. 独立任务的帧率只受自身 os_time_dly 控制，不会被 app_core 的长操作卡住。
     *
     * 注意：必须用 os_task_create()，不能用 task_create()。
     * task_create() 只用于创建系统预先注册好的任务（如 app_core/jlstream），
     * 传入未注册的名字会触发 "task info unknow" 断言并重启。
     * os_task_create() 参数：任务函数、参数、优先级、堆栈大小、消息队列长度、任务名；
     * 优先级数值越大越高，这里取 TCFG_BEAT_LED_TASK_PRIO(2)，
     * 低于 btctrler(4)/jlstream(5)，保证点灯不会抢占蓝牙与音频解码。
     * 堆栈单位是 u32 字（不是字节），TCFG_BEAT_LED_TASK_STACK=256 即 1KB。
     */
    int ret = os_task_create(beat_led_task, NULL,
                             TCFG_BEAT_LED_TASK_PRIO,        // 任务优先级：低于音频/蓝牙，避免点灯抢占
                             TCFG_BEAT_LED_TASK_STACK,       // 任务栈：单位 u32 字，256 字 = 1KB
                             0, "beat_led");                 // 队列长度 0：本任务只用自身循环，不接收消息
    printf("[beat_led] create task ret=%d\n", ret);               // 打印创建结果，便于串口确认任务是否成功
#endif

    return 0;                                                     // 初始化成功
}

/**
 * @brief  更新灯效：输入三频段能量与节拍标志，计算颜色亮度并输出到灯带
 * @param  low  低频能量 0~255（越低频越偏红）
 * @param  mid  中频能量 0~255（中频偏绿）
 * @param  high 高频能量 0~255（高频偏蓝）
 * @param  beat 1=本帧命中节拍，0=未命中
 * @return 无
 * @note   调用时机：音频分析任务中按帧率周期调用；
 * @note   风险：内部有阻塞 SPI 发送，禁止在中断上下文调用。
 */
void beat_led_update(u8 low, u8 mid, u8 high, u8 beat)
{
    if (!ws2812_is_ready()) {                                     // 驱动未就绪时不操作硬件
        return;
    }

    /* 1. 求三频段最大值，用于颜色归一化 */
    u8 max = low;                                                 // 先以低频为最大值
    if (mid > max) {                                              // 中频更大则更新
        max = mid;
    }
    if (high > max) {                                             // 高频更大则更新
        max = high;
    }

    /* 2. 颜色混合：把三个频段能量按最大分量归一化，保持色相饱满 */
    u8 target_r = 0;                                              // 目标红色分量
    u8 target_g = 0;                                              // 目标绿色分量
    u8 target_b = 0;                                              // 目标蓝色分量
    if (max) {                                                    // 有能量时才计算，静音时目标全 0
        target_r = (u8)((u16)low * 255 / max);                    // 低频占最大分量的比例映射到 R
        target_g = (u8)((u16)mid * 255 / max);                    // 中频映射到 G
        target_b = (u8)((u16)high * 255 / max);                   // 高频映射到 B
    }

    /* 3. 颜色平滑，抑制帧间抖动 */
    beat_cur_r = beat_led_smooth(beat_cur_r, target_r);           // 红色向目标值平滑逼近
    beat_cur_g = beat_led_smooth(beat_cur_g, target_g);           // 绿色向目标值平滑逼近
    beat_cur_b = beat_led_smooth(beat_cur_b, target_b);           // 蓝色向目标值平滑逼近

    /* 4. 更新节拍包络：命中冲满，未命中逐帧衰减 */
    if (beat) {                                                   // 本帧命中节拍
        beat_pulse = 255;                                         // 包络直接冲到最大值
    } else {                                                      // 未命中节拍
        beat_pulse = (u8)((u16)beat_pulse * (100 - TCFG_BEAT_LED_BEAT_DECAY) / 100); // 按衰减系数下降
    }

    /* 5. 计算本帧亮度：底色亮度 + 节拍包络带来的额外亮度 */
    u16 brightness = TCFG_BEAT_LED_BASE_BRIGHT;                   // 无节拍时的底色亮度
    brightness += (u16)(TCFG_BEAT_LED_MAX_BRIGHT - TCFG_BEAT_LED_BASE_BRIGHT) * beat_pulse / 255; // 按包络叠加亮度

    /* 6. 颜色乘以亮度后输出，亮度对三个分量等比缩放，不改变色相 */
    beat_out_r = (u8)((u16)beat_cur_r * brightness / 255);        // 红色分量乘亮度，存全局供日志对照
    beat_out_g = (u8)((u16)beat_cur_g * brightness / 255);        // 绿色分量乘亮度
    beat_out_b = (u8)((u16)beat_cur_b * brightness / 255);        // 蓝色分量乘亮度

    ws2812_set_all(beat_out_r, beat_out_g, beat_out_b);           // 全灯同色输出，完成一帧灯效
}

/**
 * @brief  复位灯效状态并熄灯
 * @param  无
 * @return 无
 * @note   用于初始化或需要立即熄灭灯带的场景
 */
void beat_led_reset(void)
{
    beat_cur_r = 0;                                               // 红色分量清零
    beat_cur_g = 0;                                               // 绿色分量清零
    beat_cur_b = 0;                                               // 蓝色分量清零
    beat_pulse = 0;                                               // 节拍包络清零

    if (ws2812_is_ready()) {                                      // 驱动已就绪才操作硬件
        ws2812_set_all(0, 0, 0);                                  // 输出全黑，立即熄灯
    }
}

#if TCFG_BEAT_LED_DEMO_EN
/**
 * @brief  生成 0~255 的三角波，用于演示三频段能量变化（无音频输入时的氛围灯数据源）
 * @param  phase 相位 0~89
 * @return 0~255 的三角波幅值
 * @note   纯整数运算，避免引入浮点三角函数；接入 FFT 后此函数不再被调用
 */
static u8 beat_led_tri(u8 phase)
{
    if (phase < 45) {                                             // 上升沿
        return (u8)((u16)phase * 255 / 45);                       // 0 线性升到 255
    }
    return (u8)((u16)(90 - phase) * 255 / 45);                    // 下降沿：255 线性降到 0
}
#endif /* TCFG_BEAT_LED_DEMO_EN */

/**
 * @brief  判断当前是否需要刷新灯效
 * @param  无
 * @return 1：需要刷新；0：空闲，可熄灯降频省电
 * @note   演示模式恒为激活；正式模式只在蓝牙音乐播放时激活；
 *         app_get_a2dp_play_status() 只读全局播放标志，可在任意任务调用。
 */
static u8 beat_led_is_active(void)
{
#if TCFG_BEAT_LED_DEMO_EN
    return 1;                                                     // 演示模式始终激活，便于联调
#elif TCFG_APP_BT_EN
    return app_get_a2dp_play_status();                            // 正式模式：蓝牙音乐播放时才点灯
#else
    return 0;                                                     // 未启用蓝牙功能时不点灯
#endif
}

/**
 * @brief  灯效任务：周期刷新灯带
 * @param  priv 未使用
 * @return 无（任务内为死循环，不会返回）
 * @note   创建后先延时 100ms，等灯带供电和 SPI 驱动稳定，避免首帧数据异常；
 * @note   空闲（无音乐播放）时熄灯并把轮询周期拉长到 TCFG_BEAT_LED_IDLE_DELAY，
 *         降低 CPU 唤醒次数，配合自适应降频降低电池功耗；
 * @note   内部会执行阻塞 SPI 发送（约 0.8ms），不放在中断中，避免影响音频等实时业务。
 */
static void beat_led_task(void *priv)
{
    u32 frame = 0;                                                // 帧计数
    u8 idle_off = 0;                                              // 空闲熄灯标志，避免重复熄灯

    os_time_dly(10);                                              // 启动后延时 100ms（1 tick = 10ms），等硬件稳定
    printf("[beat_led] task start, demo=%d, fps=%d\n",
           TCFG_BEAT_LED_DEMO_EN, TCFG_BEAT_LED_FPS);             // 打印任务启动标记，确认任务已跑起来

    while (1) {                                                   // 任务常驻循环
        if (!beat_led_is_active()) {                              // 当前无音乐播放：进入低功耗空闲
            if (!idle_off) {                                      // 只在刚进入空闲时熄灯一次
                beat_led_reset();                                 // 关闭所有灯珠
                idle_off = 1;                                     // 记录已熄灯
                printf("[beat_led] idle, leds off\n");            // 打印一次，便于确认进入空闲
            }
            os_time_dly(TCFG_BEAT_LED_IDLE_DELAY);                // 拉长轮询周期，降低 CPU 唤醒
            continue;                                             // 回到循环开头重新判断
        }
        idle_off = 0;                                             // 音乐恢复播放，退出空闲状态

#if TCFG_BEAT_LED_DEMO_EN
        /*
         * 氛围灯演示：用三角波合成 low/mid/high 三频段能量 + 每秒模拟一次节拍，
         * 驱动 beat_led_update 产生全带渐变呼吸效果。后续接入 FFT 后，把下面的
         * 合成数据替换为真实 low/mid/high/beat 即可，灯效渲染与驱动无需改动。
         * （如需逐灯频谱可视化，可改用 ws2812_set_frame(rgb_array, 15) 直接整帧渲染。）
         */
        u8 phase = (u8)(frame % 90);                              // 90 帧为一个完整颜色循环
        u8 low  = beat_led_tri(phase);                            // 低频三角波
        u8 mid  = beat_led_tri((u8)((phase + 30) % 90));          // 中频相位滞后 30 帧
        u8 high = beat_led_tri((u8)((phase + 60) % 90));          // 高频相位滞后 60 帧
        u8 beat = ((frame % TCFG_BEAT_LED_FPS) == 0) ? 1 : 0;     // 每秒模拟一次节拍

        beat_led_update(low, mid, high, beat);                    // 用合成数据驱动灯效（FFT 接入后替换为真实数据）

        if ((frame % TCFG_BEAT_LED_LOG_FRAMES) == 0) {            // 每 15 帧(0.5s)打印一次，间隔与 1s 节拍错开
            printf("[beat_led] f=%d in=%d/%d/%d beat=%d pulse=%d out=(%d,%d,%d) baud=%d\n",
                   (int)frame, low, mid, high, beat, beat_pulse,
                   beat_out_r, beat_out_g, beat_out_b,
                   (int)ws2812_get_spi_baud());                   // 打印输入三频段、节拍、包络、实际输出RGB、SPI波特率
        }

        frame++;                                                  // 帧计数递增
#endif

        os_time_dly(100 / TCFG_BEAT_LED_FPS);                     // 按帧率休眠：30fps 对应 3 个 tick（30ms）
    }
}

late_initcall(beat_led_init);                                     // 系统初始化完成后自动初始化灯效模块

#endif /* TCFG_BEAT_LED_ENABLE */
