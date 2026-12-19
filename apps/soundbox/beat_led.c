/*******************************************************************************
 * 文件名称：beat_led.c
 * 功能描述：拾音律动灯效——麦克风采集 + FFT 频谱 + 节拍检测 + 节奏门控
 * 设计说明：
 *   1. 数据流：MIC2(PG8/ADC2) DMA采集 → 256点定点FFT → 5频段能量 →
 *      节拍候选(能量通量) → 节奏门控(是否成节奏的音乐) → 场景渲染(scene_manager)；
 *   2. 本模块负责拾音分析与节拍判定，灯效画面全部由 scene_manager 统一渲染输出；
 *   3. 节拍检测只回答"有没有能量突增"，是否算"音乐的一拍"由 rhythm_gate 裁决，
 *      拍桌/关门这类孤立声音过不了门控，不会驱动灯带乱闪。
 * 注意事项：
 *   - ADC回调在中断上下文：只做累加与入队，禁止 printf/延时/阻塞操作；
 *   - scene_render()/WS2812 发送为阻塞操作（约0.8ms），只在灯效任务中调用。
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
#include "scene_manager.h"                    // 场景状态机：灯效渲染统一走 scene_render()
#include "rhythm_gate.h"                      // 节奏门控：区分"成节奏的音乐"与零散声音
#include "audio_adc.h"                        // audio_adc_mic_* 接口：设增益/采样率/缓冲/回调/启动
#include "adc_file.h"                         // adc_file_mic_open：按可视化配置打开 MIC2(ADC2/PG8)
extern struct audio_adc_hdl adc_hdl;          // ADC 模块句柄，audio_setup.c 启动时已初始化完成

#if TCFG_BEAT_LED_ENABLE

/* ================= PG8(MIC2/ADC2) 拾音采集与频谱分析 ================= */
/*
 * 注意变量定义顺序：DMA写缓冲越界会顺延覆盖后面的变量，
 * 因此把“回调句柄/统计量”放在缓冲之前，并给缓冲预留2倍余量，
 * 避免 handler 指针被采样数据冲掉后跳到非法地址（会直接死机）。
 */
static struct adc_mic_ch mic_capture_ch;                    // MIC2 通道句柄
static struct audio_adc_output_hdl mic_capture_output_hdl;  // ADC采样回调句柄，必须放在DMA缓冲之前
static volatile u32 mic_sum_sq;      // 平方和累加（样本先右移6位再平方，防止u32溢出）
static volatile u32 mic_peak;        // 采样绝对值峰值 0~32767
static volatile u32 mic_sample_cnt;  // 累加采样点数
static u32 mic_rms;                  // 最近一次统计的RMS幅度 0~32767
static u32 mic_pp;                   // 最近一次统计的峰峰值(去直流后的交流幅度)，用于映射亮度
static volatile s32 mic_sum;         // 有符号样点累加，用于求直流中心(可为负)
static volatile s16 mic_dbg[8];      // 最近一次中断的连续8个原始样点(s16有符号)，用于观察波形是否平滑
static volatile s16 mic_min = 32767; // 本窗口内最小样点(有符号)
static volatile s16 mic_max = -32768;// 本窗口内最大样点(有符号)
static volatile u32 mic_last_ptr;    // 最近一次回调传进来的数据指针，确认DMA目标地址
static volatile int mic_last_len;    // 最近一次回调长度

/* DMA采样缓冲：128点/块 × 2块，按4字节/样本预留余量(兼容库的32bit对齐)，共2KB */
static s16 mic_dma_buf[TCFG_BEAT_MIC_IRQ_POINTS * 2 * TCFG_BEAT_MIC_BUF_NUM * 2] __attribute__((aligned(4)));

/**
 * @brief  整数开平方（逐位逼近），用于计算RMS
 * @param  x 被开方数
 * @return x 的整数平方根
 * @note   纯整数运算避免引入浮点库；采集统计每0.5秒调用一次，
 *         此外 beat_fft_process() 每帧会对各bin逐点调用，开销已计入FFT耗时
 */
static u32 mic_isqrt(u32 x)
{
    u32 res = 0;                                   // 平方根结果
    u32 bit = 1u << 30;                            // 从最高偶数位开始试探
    while (bit > x) {                              // 找到不大于x的最高位
        bit >>= 2;                                 // 每次降两位
    }
    while (bit) {                                  // 逐位逼近
        if (x >= res + bit) {                      // 该位可置1
            x -= res + bit;                        // 减去已确定部分
            res = (res >> 1) + bit;                // 更新结果
        } else {
            res >>= 1;                             // 该位置0
        }
        bit >>= 2;                                 // 处理下一位
    }
    return res;                                    // 返回整数平方根
}

static void beat_fft_feed(s16 s);                                // FFT采集入队函数前置声明(定义在统计函数之后)

/**
 * @brief  ADC采样输出回调（中断上下文）
 * @param  priv 未使用
 * @param  data 采样数据（s16，ADC多槽交错流，需按stride抽取本通道，非单声道纯流）
 * @param  len  数据长度（字节）
 * @return 无
 * @note   中断上下文：只做整数累加，禁止printf/延时/阻塞操作；
 * @note   每8ms中断一次(128点@16k)，0.5秒约62次中断，累加值不会溢出u32。
 */
static void mic_capture_output(void *priv, s16 *data, int len)
{
    if ((data == NULL) || (len <= 0) || (len > (int)sizeof(mic_dma_buf))) { // 防御：指针非法或长度异常直接丢弃，避免野指针访问死机
        return;
    }
    int total = len / 2;                           // 交错流总样本数(u16)
    int stride = (adc_hdl.max_adc_num > 0) ? adc_hdl.max_adc_num : TCFG_BEAT_MIC_FRAME_STRIDE; // 帧宽=ADC硬件扫描槽数(SDK固定4槽)，无值时用宏兜底
    int n = total / stride;                        // 本通道实际样本数
    mic_last_ptr = (u32)data;                      // 记录回调数据指针
    mic_last_len = len;                            // 记录回调长度
    const s16 *src = (const s16 *)data;            // ADC数据按有符号16bit解析(实测本通道以0为中心，DCC已去直流)
    if (n >= 8) {                                  // 记录本通道连续8个样点
        for (int i = 0; i < 8; i++) {
            mic_dbg[i] = src[i * stride];          // 只取每帧第0槽(实测MIC2在槽0)
        }
    }
    for (int i = 0; i < n; i++) {                  // 只遍历本通道样本
        s16 s = src[i * stride];                   // 当前有符号样点 -32768~32767，跳过其余通道槽
        if (s < mic_min) {                         // 记录窗口最小值
            mic_min = s;
        }
        if (s > mic_max) {                         // 记录窗口最大值
            mic_max = s;
        }
        mic_sum += s;                              // 累加用于求直流中心
        s32 a = (s < 0) ? -s : s;                  // 取绝对值
        if ((u32)a > mic_peak) {                   // 更新峰值
            mic_peak = (u32)a;
        }
        s32 q = s >> 6;                            // 右移6位缩小动态范围，防止平方累加溢出u32
        mic_sum_sq += (u32)(q * q);                // 累加平方和
        beat_fft_feed(s);                          // 同时送入FFT采集缓冲，凑满256点后由任务做频谱分析
    }
    mic_sample_cnt += n;                           // 累加样本数
}

/**
 * @brief  打开MIC2(PG8/ADC2)采集并启动
 * @param  无
 * @return 无
 * @note   用 adc_file_mic_open 直接套用可视化配置（ADC2/PG8 + PA0 MIC_LDO供电），
 *         再覆盖增益/采样率/缓冲，保证与实际配置工具一致；
 * @note   必须在 audio_adc_init() 之后调用，本工程在 audio_setup 启动阶段已完成。
 */
static void mic_capture_init(void)
{
    /* 打印运行时ADC平台配置：它来自可视化配置下发的文件，可能与sdk_config.h里的宏不一致 */
    struct adc_platform_cfg *pcfg = audio_adc_platform_get_cfg();              // 取运行时ADC平台配置
    printf("[mic] cfg: mode=%d ain=%d bias=%d rsel=%d dcc=%d power_io=0x%04x\n",
           pcfg[2].mic_mode, pcfg[2].mic_ain_sel, pcfg[2].mic_bias_sel,
           pcfg[2].mic_bias_rsel, pcfg[2].mic_dcc, pcfg[2].power_io);          // MIC2对应下标2
    int ret_open = adc_file_mic_open(&mic_capture_ch, AUDIO_ADC_MIC_2);         // 打开MIC2，供电/偏置全部由sdk_config.h的TCFG_ADC2_*宏决定
    int ret_gain = audio_adc_mic_set_gain(&mic_capture_ch, AUDIO_ADC_MIC_2, TCFG_BEAT_MIC_ADC_GAIN); // 设置模拟增益
    int ret_sr = audio_adc_mic_set_sample_rate(&mic_capture_ch, TCFG_BEAT_MIC_SAMPLE_RATE); // 设置采样率16kHz
    int ret_buf = audio_adc_mic_set_buffs(&mic_capture_ch, mic_dma_buf,
                                          TCFG_BEAT_MIC_IRQ_POINTS * 2, TCFG_BEAT_MIC_BUF_NUM); // 设置DMA采样缓冲
    mic_capture_output_hdl.handler = mic_capture_output;                        // 绑定采样回调
    mic_capture_output_hdl.priv = NULL;                                         // 无私有参数
    audio_adc_add_output_handler(&adc_hdl, &mic_capture_output_hdl);            // 注册采样回调
    /* 返回值必须在启动之前打印：一旦启动后中断里崩溃，这行是唯一线索 */
    printf("[mic] init: open=%d gain=%d sr=%d buf=%d stride=%d\n",
           ret_open, ret_gain, ret_sr, ret_buf, TCFG_BEAT_MIC_FRAME_STRIDE); // 打印返回值与抽帧步长
    printf("[mic] hdl: ch_num=%d max_num=%d mic_ch=%d\n",
           adc_hdl.channel_num, adc_hdl.max_adc_num, mic_capture_ch.channel); // 打印ADC交错通道数与本通道索引
    audio_adc_mic_start(&mic_capture_ch);                                       // 启动采样
    printf("[mic] capture start: ch=MIC2(PG8/ADC2) sr=%d gain=%d points=%d\n",
           TCFG_BEAT_MIC_SAMPLE_RATE, TCFG_BEAT_MIC_ADC_GAIN, TCFG_BEAT_MIC_IRQ_POINTS); // 打印启动参数
}

/**
 * @brief  统计并打印最近一个窗口的采集能量
 * @param  无
 * @return 无
 * @note   在任务上下文调用；读取累加量时关中断形成短临界区，避免与ADC中断竞争导致数据撕裂
 */
static void mic_capture_stats(void)
{
    local_irq_disable();                           // 进入短临界区
    u32 sum = mic_sum_sq;                          // 取平方和
    s32 ssum = mic_sum;                            // 取有符号样点累加和
    u32 cnt = mic_sample_cnt;                      // 取样本数
    s16 vmin = mic_min;                            // 取窗口最小值(有符号)
    s16 vmax = mic_max;                            // 取窗口最大值(有符号)
    mic_sum_sq = 0;                                // 清零，开始下一统计窗口
    mic_sum = 0;                                   // 清零样点累加
    mic_min = 32767;                               // 最小值重置
    mic_max = -32768;                              // 最大值重置
    mic_sample_cnt = 0;
    mic_peak = 0;
    local_irq_enable();                            // 退出临界区

    if (cnt) {                                     // 有采样数据才计算
        u32 mean = sum / cnt;                      // 平均平方（样本右移6位后的平方平均）
        mic_rms = mic_isqrt(mean) << 6;            // 开方后左移6位还原幅度
    } else {
        mic_rms = 0;                               // 无数据视为静音
    }
    mic_pp = (u32)((s32)vmax - (s32)vmin);         // 峰峰值=最大-最小(有符号)，直接反映交流幅度
    printf("[mic] dc=%d pp=%d rms=%d n=%d s=%d,%d,%d,%d,%d,%d,%d,%d\n",
           cnt ? (int)(ssum / (s32)cnt) : 0, (int)mic_pp, (int)mic_rms, (int)cnt,
           (int)mic_dbg[0], (int)mic_dbg[1], (int)mic_dbg[2], (int)mic_dbg[3],
           (int)mic_dbg[4], (int)mic_dbg[5], (int)mic_dbg[6], (int)mic_dbg[7]); // dc=有符号直流中心, pp=峰峰值, s=连续8个原始样点
}
#include "fft_tab.h"                                                 // 256点FFT旋转因子表(Q15，由Node精确生成)

static s16 fft_in[TCFG_BEAT_FFT_POINTS];                             // 采集缓冲：存本通道连续样点，填满后置标志(512B)
static s16 fft_re[TCFG_BEAT_FFT_POINTS];                             // FFT实部工作区(512B)
static s16 fft_im[TCFG_BEAT_FFT_POINTS];                             // FFT虚部工作区(512B)
static volatile u8 fft_ready;                                        // 1=缓冲已填满，任务可处理；处理期间ISR暂停填充避免撕裂
static u16 fft_wr;                                                   // 采集写指针
static u32 fft_skip_cnt;                                             // 帧计数，用于降低打印频率
static u32 fft_band[5];                                              // 最新一帧FFT的5段平均幅度，任务上下文读写、ISR不碰，无需volatile；供节拍检测与灯效渲染共享
static u32 fft_peak_mag;                                             // 最新一帧FFT的峰值幅度，供机械冲击否决(次声峰判据)用
static u8  fft_peak_bin;                                             // 最新一帧FFT峰值所在bin，bin<=2对应≤31Hz次声区，敲桌/拍打主峰在此
static u32 beat_voice_prev;                                          // 上一帧人声带(b2+b3)能量，供人声否决求差分用，仅在灯效任务访问
static u8  beat_sustain_ok_last;                                     // 最近一次持续性判据结果：1=持续发声像音乐 0=断续/安静，供rhythm_gate退出判定使用

/**
 * @brief  把单个样点送入FFT采集缓冲（中断上下文）
 * @param  s 有符号样点
 * @return 无
 * @note   中断上下文：只做赋值与自增；fft_ready置位期间直接丢弃样点，
 *         保证任务侧处理时缓冲不被改写（处理一帧约0.5ms，丢几毫秒数据对律动无影响）
 */
static void beat_fft_feed(s16 s)
{
    if (fft_ready) {                                                 // 任务正在处理上一帧
        return;                                                      // 丢弃当前样点，避免数据撕裂
    }
    fft_in[fft_wr++] = s;                                            // 写入采集缓冲
    if (fft_wr >= TCFG_BEAT_FFT_POINTS) {                            // 缓冲已满
        fft_wr = 0;                                                  // 写指针归零，下一帧从头开始
        fft_ready = 1;                                               // 通知任务可以处理
    }
}

/**
 * @brief  对采集缓冲执行256点定点FFT并打印各频段能量
 * @param  无
 * @return 无
 * @note   任务上下文调用；Q15定点、每级蝶形右移1位防溢出；
 *         频率分辨率 = 采样率/N = 4000/256 ≈ 15.6Hz，最高分析到2kHz
 */
static void beat_fft_process(void)
{
    const int N = TCFG_BEAT_FFT_POINTS;                              // FFT点数
    int i, j, len;

    for (i = 0; i < N; i++) {                                        // 拷贝采集数据到实部
        fft_re[i] = fft_in[i];                                       // 输入为实信号
        fft_im[i] = 0;                                               // 虚部清零
    }

    for (i = 1, j = 0; i < N; i++) {                                 // 位反转重排
        int bit = N >> 1;                                            // 从最高位开始
        for (; j & bit; bit >>= 1) {                                 // 找到第一个可翻转位
            j ^= bit;                                                // 逐位翻转
        }
        j ^= bit;                                                    // 翻转该位
        if (i < j) {                                                 // 只交换一次，避免重复
            s16 t = fft_re[i]; fft_re[i] = fft_re[j]; fft_re[j] = t;
            t = fft_im[i]; fft_im[i] = fft_im[j]; fft_im[j] = t;
        }
    }

    for (len = 2; len <= N; len <<= 1) {                             // 逐级蝶形运算
        int half = len >> 1;                                         // 本级半长度
        int step = N / len;                                          // 旋转因子查表步进
        for (i = 0; i < N; i += len) {                               // 遍历每个蝶形组
            for (j = 0; j < half; j++) {                             // 组内每个蝶形
                int tw = j * step;                                   // 旋转因子索引
                s32 wr = fft_tw_cos[tw];                             // cos分量(Q15)
                s32 wi = -fft_tw_sin[tw];                            // -sin分量(Q15)，对应e^-j
                s32 xr = fft_re[i + j + half];                       // 下半支实部
                s32 xi = fft_im[i + j + half];                       // 下半支虚部
                s32 tr = (xr * wr - xi * wi) >> 15;                  // 乘旋转因子(Q15归一)
                s32 ti = (xr * wi + xi * wr) >> 15;                  // 乘旋转因子虚部
                s32 ur = fft_re[i + j];                              // 上半支实部
                s32 ui = fft_im[i + j];                              // 上半支虚部
                fft_re[i + j]        = (s16)((ur + tr) >> 1);        // 和分支右移1位防溢出
                fft_im[i + j]        = (s16)((ui + ti) >> 1);        // 和分支虚部
                fft_re[i + j + half] = (s16)((ur - tr) >> 1);        // 差分支实部
                fft_im[i + j + half] = (s16)((ui - ti) >> 1);        // 差分支虚部
            }
        }
    }

    /* 频段划分(按bin)：1~7=16-125Hz，8~15=125-250Hz，16~31=250-500Hz，32~63=500-1k，64~127=1k-2k */
    static const u8 band_edge[6] = {1, 8, 16, 32, 64, 128};           // 五个频段的bin边界
    u32 band_sum[5] = {0};                                            // 各频段幅度累加
    u32 peak_mag = 0;                                                 // 峰值幅度
    u8 peak_bin = 0;                                                  // 峰值所在bin

    for (i = 1; i < N / 2; i++) {                                     // 只分析0~Nyquist
        u32 rr = (u32)((s32)fft_re[i] * fft_re[i]);                   // 实部平方
        u32 ii = (u32)((s32)fft_im[i] * fft_im[i]);                   // 虚部平方
        u32 mag = mic_isqrt(rr + ii);                                 // 该bin幅度
        if (mag > peak_mag) {                                         // 记录峰值bin
            peak_mag = mag;
            peak_bin = (u8)i;
        }
        for (j = 0; j < 5; j++) {                                     // 归入对应频段
            if ((i >= band_edge[j]) && (i < band_edge[j + 1])) {      // bin落在该频段内
                band_sum[j] += mag;                                  // 累加幅度
                break;                                                // 命中即跳出
            }
        }
    }

    u32 b0 = band_sum[0] / 7;                                         // 16-125Hz   平均幅度(7个bin)
    u32 b1 = band_sum[1] / 8;                                         // 125-250Hz  平均幅度
    u32 b2 = band_sum[2] / 16;                                        // 250-500Hz
    u32 b3 = band_sum[3] / 32;                                        // 500-1000Hz
    u32 b4 = band_sum[4] / 64;                                        // 1000-2000Hz

    fft_skip_cnt++;                                                   // FFT帧计数递增
    if ((fft_skip_cnt & 7) == 0) {                                    // 每8帧(约0.5秒)打印一次，避免串口刷屏
        printf("[fft] b16-125=%d b125-250=%d b250-500=%d b500-1k=%d b1k-2k=%d peak=%d bin=%d\n",
               (int)b0, (int)b1, (int)b2, (int)b3, (int)b4,
               (int)peak_mag, (int)peak_bin);                         // 打印五段能量与最强频点(bin×15.6Hz≈频率)
    }

    fft_band[0] = b0; fft_band[1] = b1; fft_band[2] = b2; fft_band[3] = b3; fft_band[4] = b4; // 存全局，供节拍检测与场景渲染共享
    fft_peak_mag = peak_mag;                                         // 存峰值幅度，供机械冲击否决用
    fft_peak_bin = peak_bin;                                         // 存峰值bin，敲桌主峰常在bin1(15.6Hz)次声区
}

/**
 * @brief  读取最新一帧FFT的指定频段能量
 * @param  idx 频段序号 0~4（b0 16-125 / b1 125-250 / b2 250-500 / b3 500-1k / b4 1k-2k）
 * @return 该频段平均幅度，越界返回0
 * @note   供 scene_manager 的观景律动读取能量；任务上下文顺序调用，无竞争
 */
u32 beat_led_get_fft_band(u8 idx)
{
    return (idx < 5) ? fft_band[idx] : 0;     // 越界保护，避免数组越界读
}

/**
 * @brief  节拍检测：人声抑制 + 低频鼓点通量(onset)，输出本FFT帧是否命中节拍
 * @param  无
 * @return 1=本帧命中节拍，0=未命中
 * @note   调用时机：每处理完一帧FFT(beat_fft_process)后调用一次，约15.6次/秒；
 * @note   任务上下文，与fft_band同任务顺序访问，无竞争；
 * @note   检测频段锁定125~500Hz(b1+b2)：军鼓基频与和弦变化集中在这里，同时避开b0的50Hz工频、
 *         桌面振动、呼吸气流等"人人都响"的低频成分——那是敲桌子/关门/脚步的最强区，没有区分度。
 *         人声抑制原理：说话共振峰集中在250Hz~1kHz(b2+b3)且音节内起伏碎，鼓点则是b1起主导的单次陡升。
 *         故要求"人声带通量 > 检测带通量×K"才否决，把说话挡在能量层。
 * @note   算法：flux=max(0, 当前能量−上一帧)，只取正向突变；阈值=滑窗平均×倍率(受下限保护)；
 *         命中后进入不应期。是否算"音乐的一拍"仍由 rhythm_gate 时间层最终裁决。
 */
static u8 beat_detect(void)
{
    static u32 flux_win[TCFG_BEAT_WIN_FRAMES];   // 通量滑窗：存最近N帧的通量，用于求自适应阈值
    static u8  win_idx;                          // 滑窗环形写指针
    static u32 win_sum;                          // 滑窗累加和，避免每帧O(N)重算
    static u8  win_filled;                       // 滑窗是否已填满(前N帧平均偏小，靠下限保护)
    static u32 prev_lowmid;                      // 上一帧的检测带能量，用于求差分
    static u8  refractory;                       // 不应期剩余帧数，>0时屏蔽新触发
#if TCFG_MUSIC_SUSTAIN_EN
    static u8  sustain_win[TCFG_MUSIC_SUSTAIN_WIN]; // 响帧滑窗：1=本帧能量明显高于底噪，用于音乐持续性判据
    static u8  sustain_idx;                      // 响帧滑窗环形写指针
    static u8  sustain_cnt;                      // 滑窗已填充数量(饱和在WIN)
#endif

    u32 kick  = fft_band[1] + fft_band[2];       // 检测带：125-250Hz(b1)+250-500Hz(b2)，军鼓/和弦变化集中区，避开b0工频与桌面振动
    u32 voice = fft_band[2] + fft_band[3];       // 人声带：250-500Hz(b2)+500-1k(b3)，人声共振峰集中区
    u32 lowmid = kick;                           // 节拍检测能量=检测带，与rhythm_gate传入的b1+b2完全一致，门限与候选同源
    u32 flux = (lowmid > prev_lowmid) ? (lowmid - prev_lowmid) : 0; // 能量通量：只取正向上升沿(onset)
    prev_lowmid = lowmid;                        // 更新历史值，供下一帧求差

#if TCFG_MUSIC_SUSTAIN_EN
    /* 音乐持续性判据（能量层最有效的一招）：
     * 音乐是"持续发声"的，乐器/和弦一路不断，能量几乎每帧都高于环境底噪；
     * 敲桌/关门是孤立冲击，响一下就静；说话音节之间、词句之间有大量停顿。
     * 统计最近1秒内"响帧"占比，音乐≥70%，敲桌<20%，说话40~60%，据此把后两者挡掉。
     * 该判据只看"是否持续有声"，与音量绝对值无关，小音量音乐同样适用。 */
    u32 nf = rhythm_gate_get_noise_floor();                          // 取稳态底噪(由 rhythm_gate 上一帧更新)
    /* 响帧判定取"相对门"与"绝对下限"两者都满足：
     * 只靠相对门时，环境底噪低到10会让门限变成15，任何声音都算响帧，判据完全失效；
     * 加绝对下限40后，说话的停顿帧、敲桌的间隙帧会被正确记为静音帧。 */
    u8 loud = ((lowmid > TCFG_MUSIC_LOUD_MIN) &&
               (lowmid * 10 > nf * TCFG_MUSIC_LOUD_K_X10)) ? 1 : 0; // 本帧是否为响帧
    sustain_win[sustain_idx] = loud;                                 // 写入滑窗
    if (++sustain_idx >= TCFG_MUSIC_SUSTAIN_WIN) {                   // 环形指针前移
        sustain_idx = 0;
    }
    if (sustain_cnt < TCFG_MUSIC_SUSTAIN_WIN) {                      // 已填充数量递增，饱和在WIN
        sustain_cnt++;
    }
    u8 loud_cnt = 0;                                                 // 窗口内响帧计数
    for (u8 i = 0; i < sustain_cnt; i++) {
        loud_cnt += sustain_win[i];
    }
    u8 sustain_ok = 1;                                               // 窗口未填满时放行(开局最多1秒)，避免音乐刚起被挡
    if (sustain_cnt >= TCFG_MUSIC_SUSTAIN_WIN) {                     // 填满后按占比判定
        sustain_ok = (loud_cnt * 100 >= TCFG_MUSIC_SUSTAIN_WIN * TCFG_MUSIC_SUSTAIN_X100) ? 1 : 0;
    }
#endif

    /* 人声否决（双条件 OR，任一满足即判为说话）：
     *   条件① 通量比：vflux > kflux × 160%（原主力判据，但大声说话时 b2 共振峰同时拉高 kick→kflux 也跳，比值可能降到 160% 以下漏过）
     *   条件② 能量比：voice(b2+b3) > kick(b1+b2) × 120%（新增强判据，说话稳定 1.2~2.5 倍，音乐底鼓约 0.3~0.8 倍，不因音量变化而失真）
     * 两个条件互补：大声说话可能侥幸过①，但 voice/kick 能量比②是结构性特征，不会被音量污染。 */
    u32 kflux = flux;                            // 检测带通量(本帧上升沿)
    u32 vflux = (voice > beat_voice_prev) ? (voice - beat_voice_prev) : 0; // 人声带通量
    beat_voice_prev = voice;                     // 更新人声带历史值(见文件顶部静态变量定义)
    u8 voice_reject = 0;
    /* 人声否决只在入场阶段生效(严格挡说话)；进入律动后放行，否则人声唱歌/带人声段落被大量 VOICE-REJECT
     * 砍掉节拍，合法间隔断档>4.5秒会误判 no rhythm 退出(日志 03:14.662 实测)。 */
    if (!rhythm_gate_is_active()) {
        if (vflux * 100 > kflux * TCFG_BEAT_VOICE_REJECT_X100) { // 条件①：中频通量占优
            voice_reject = 1;
        }
        if (voice * 100 > kick * TCFG_BEAT_VOICE_KICK_RATIO_X100) { // 条件②：人声带能量占优(说话结构性特征)
            voice_reject = 1;
        }
    }

    /* 机械冲击否决：敲桌/拍打/摔落与底鼓同为低频瞬态，频段无法区分，但有两个鼓点几乎不具备的硬特征：
     *   ①次声主峰：真鼓点主峰在60~120Hz(bin4~8)，敲桌冲击主峰塌到bin<=2(≤31Hz)且幅度远超背景(实测peak=232~417@bin1，背景<100)；
     *   ②MIC过载：拍打时气流直冲MIC削波，峰峰值pp远高于音乐(实测敲桌1.3万~1.9万 vs 音乐<5400)。
     * 命中任一即掐掉候选。pp每0.5秒才统计一次是慢变量，仅作辅助；次声主峰每帧刷新是主力判据。 */
    u8 impact_reject = 0;
#if TCFG_IMPACT_REJECT_EN
    if ((TCFG_IMPACT_SUBSONIC_MAG) &&
        (fft_peak_bin <= 2) && (fft_peak_mag > TCFG_IMPACT_SUBSONIC_MAG)) {
        impact_reject = 1;                       // 次声主峰过强：机械冲击而非鼓点
    }
    if ((TCFG_IMPACT_PP_MAX) && (mic_pp > TCFG_IMPACT_PP_MAX)) {
        impact_reject = 1;                       // MIC峰峰值过载：拍打削波
    }
#endif

    /* 滑窗更新：用新通量替换最旧值，维护累加和 */
    win_sum -= flux_win[win_idx];                // 减去将被覆盖的旧值
    flux_win[win_idx] = flux;                    // 写入新通量
    win_sum += flux;                             // 加上新值
    if (++win_idx >= TCFG_BEAT_WIN_FRAMES) {     // 环形写指针前移
        win_idx = 0;
        win_filled = 1;                          // 绕回一圈说明窗口已填满
    }

    /* 自适应阈值：滑窗平均 × 倍率，并受下限保护，防止安静底噪误触发 */
    u32 avg = win_filled ? (win_sum / TCFG_BEAT_WIN_FRAMES) : 0;
    u32 threshold = avg * TCFG_BEAT_THRESHOLD_X100 / 100;
    if (threshold < TCFG_BEAT_MIN_THRESHOLD) {   // 阈值下限兜底
        threshold = TCFG_BEAT_MIN_THRESHOLD;
    }

    /* 不应期倒计时：每帧减1，到0才允许再次触发 */
    if (refractory > 0) {
        refractory--;
    }

    /* 能量层命中判据：通量超阈值 且 不在不应期 且 未被人声/冲击否决 且 音乐持续在场，才作为节拍候选 */
    u8 beat = 0;
#if TCFG_MUSIC_SUSTAIN_EN
    /* 持续性判据结果：
     * - 入场阶段(未律动)：sustain_ok 原样生效，挡敲桌/说话/关门的零散能量；
     * - 维持阶段(已律动)：如果 TCFG_MUSIC_SUSTAIN_GATE_AFTER_ACTIVE_EN=1，直接放行。
     *   原因：律动期间时间层(IOI稳定性)已接管节奏判定，能量层不应再卡 onset；
     *   否则间奏/稀疏鼓点会触发 sustain→onset断→ioi_cnt起不来→stale跑到→退出，两层锁死导致刚进就退。 */
    u8 sustain_pass = sustain_ok;
#if TCFG_MUSIC_SUSTAIN_GATE_AFTER_ACTIVE_EN
    if (rhythm_gate_is_active()) {
        sustain_pass = 1;                       // 律动期间不再卡 sustain，让 onset 持续输出
    }
#endif
#else
    u8 sustain_pass = 1;                         // 未启用持续性判据：恒放行
    u8 loud_cnt = 0;                             // 以下三个仅用于统一打印格式
    u8 sustain_cnt = 0;
    u8 sustain_ok = 1;
#endif
    beat_sustain_ok_last = sustain_ok;           // 保存本帧持续性结果，供 rhythm_gate 退出判定使用
    if ((flux > threshold) && (refractory == 0) && !voice_reject && !impact_reject && sustain_pass) {
        beat = 1;                                // 产生一个节拍候选
        refractory = TCFG_BEAT_REFRACTORY;       // 命中后装入不应期，防止一拍多触发
    }
    if ((flux > threshold) || (vflux > threshold) || impact_reject) { // 命中或被否决都打一行，便于现场核对
        printf("[beat] kflux=%d vflux=%d thr=%d kick=%d voice=%d pk=%d@%d sus=%d/%d/%d%s%s\n",
               (int)kflux, (int)vflux, (int)threshold, (int)kick, (int)voice,
               (int)fft_peak_mag, (int)fft_peak_bin,
               (int)loud_cnt, (int)sustain_cnt, (int)sustain_ok, // 持续性：响帧数/窗口长度/是否通过
               voice_reject ? " VOICE-REJECT" : "",       // 被判为说话掐掉
               impact_reject ? " IMPACT-REJECT" : "");    // 被判为敲桌/拍打掐掉
    }
    return beat;
}
static void beat_led_task(void *priv);         // 灯效任务前置声明，供 beat_led_init 创建任务使用

/**
 * @brief  初始化灯效模块（含 WS2812 驱动初始化）
 * @param  无
 * @return 0：初始化完成；-1：灯带初始化失败（直接返回，不再创建灯效任务，模块保持熄灭）
 * @note   调用时机：late_initcall 阶段自动执行，也可由业务层显式调用；
 * @note   若 WS2812 初始化失败则返回 -1，模块保持熄灭状态。
 */
int beat_led_init(void)
{
    if (ws2812_init()) {                                          // 初始化灯带驱动，失败则不再继续
        printf("[beat_led] ws2812 init fail\n");                  // 打印失败原因，便于串口定位
        return -1;                                                // 返回失败，调用方可知灯效不可用
    }

    beat_led_reset();                                             // 熄灯，保证从黑灯状态开始
    printf("[beat_led] init ok, fps=%d\n", TCFG_BEAT_LED_FPS);    // 打印初始化结果与帧率

    /*
     * 灯效任务：使用独立任务而不是在主任务(app_core)里挂 sys_timer_add。
     * 原因：
     *   1. sys_timer_add 的回调运行在“调用 add 的那个线程”里（见 interface/system/timer.h），
     *      app_core 同时承担按键、模式切换、UI 消息分发，点灯阻塞会拖慢整条事件链；
     *   2. 每帧要做 256点FFT + 节拍检测 + 场景渲染，叠加 0.78ms 点灯后超过 2ms 回调上限，
     *      放主任务会挤占按键与模式切换的处理时间；
     *   3. 独立任务的帧率只受自身 os_time_dly 控制，不会被 app_core 的长操作卡住。
     *
     * 注意：必须用 os_task_create()，不能用 task_create()。
     * task_create() 只用于创建系统预先注册好的任务（如 app_core/jlstream），
     * 传入未注册的名字会触发 "task info unknow" 断言并重启。
     * os_task_create() 参数：任务函数、参数、优先级、堆栈大小、消息队列长度、任务名；
     * 优先级数值越大越高，这里取 TCFG_BEAT_LED_TASK_PRIO(2)，
     * 低于 jlstream/btstack(3)、btctrler(4) 与音频子线程(5)，保证点灯不会抢占蓝牙与音频解码。
     * 堆栈单位是 u32 字（不是字节），TCFG_BEAT_LED_TASK_STACK=1024 即 4KB。
     */
    int ret = os_task_create(beat_led_task, NULL,
                             TCFG_BEAT_LED_TASK_PRIO,        // 任务优先级：低于音频/蓝牙，避免点灯抢占
                             TCFG_BEAT_LED_TASK_STACK,       // 任务栈：单位 u32 字，1024 字 = 4KB
                             0, "beat_led");                 // 队列长度 0：本任务只用自身循环，不接收消息
    printf("[beat_led] create task ret=%d\n", ret);               // 打印创建结果，便于串口确认任务是否成功

    return 0;                                                     // 初始化成功
}

/**
 * @brief  复位灯效状态并熄灯
 * @param  无
 * @return 无
 * @note   用于初始化或需要立即熄灭灯带的场景
 */
void beat_led_reset(void)
{
    if (ws2812_is_ready()) {                                      // 驱动已就绪才操作硬件
        ws2812_set_all(0, 0, 0);                                  // 输出全黑，立即熄灯
    }
}

/**
 * @brief  灯效任务：周期刷新灯带
 * @param  priv 未使用
 * @return 无（任务内为死循环，不会返回）
 * @note   创建后先延时 100ms，等灯带供电和 SPI 驱动稳定，避免首帧数据异常；
 * @note   灯带常亮工作（进入场景状态机后不再按播放状态熄灯），由场景决定实际显示内容；
 * @note   内部会执行阻塞 SPI 发送（约 0.8ms），不放在中断中，避免影响音频等实时业务。
 */
static void beat_led_task(void *priv)
{
    u32 frame = 0;                                                // 帧计数
    u32 now_ms = 0;                                               // 毫秒时基：供节奏门控计算节拍间隔，按帧时长累加

    os_time_dly(10);                                              // 启动后延时 100ms（1 tick = 10ms），等硬件稳定
    printf("[beat_led] task start, fps=%d\n", TCFG_BEAT_LED_FPS); // 打印任务启动标记，确认任务已跑起来

    mic_capture_init();                                           // 打开MIC2(PG8/ADC2)采集，产品核心功能常开

    rhythm_gate_init();                                           // 初始化节奏门控：清底噪、间隔缓冲与律动状态
    scene_init();                                                 // 初始化场景状态机，载入上电默认场景
    scene_boot_animation();                                       // 播放上电流水渐亮动画，结束后进入正常渲染
    fft_ready = 0;                                                // 丢弃上电动画期间积压的旧采集帧(含ADC启动冲击)，避免开局假节拍

    while (1) {                                                   // 任务常驻循环
        /*
         * 拾音主循环：每凑满256点做一帧FFT → 节拍检测 → 节奏门控裁决 → 按当前场景整帧渲染；
         * FFT约15.6帧/秒，灯效渲染30帧/秒，两次FFT之间场景保持、脉冲按时间衰减，视觉流畅。
         */
        u8 beat_now = 0;                                          // 本灯效帧是否真的闪一下(需同时通过能量层与节奏层)
        if (fft_ready) {                                          // 采集缓冲已凑满256点
            beat_fft_process();                                   // 定点FFT，更新全局fft_band[5]并节流打印[fft]
            fft_ready = 0;                                        // 释放缓冲，ISR继续填充下一帧
            u8 onset = beat_detect();                             // 能量层：只产出"节拍候选"，不代表要闪
            beat_now = rhythm_gate_process(now_ms,                               // 时间层：节奏门控最终裁决
                                           beat_led_get_fft_band(1) + beat_led_get_fft_band(2), // lowmid=b1+b2(125~500Hz)，底噪门/迟滞用
                                           beat_led_get_fft_band(2) + beat_led_get_fft_band(3), // voice=b2+b3(250~1kHz)，保留参数
                                           onset,                                // 能量层产出的节拍候选
                                           beat_sustain_ok_last);                // 最近1秒响帧占比是否达标(持续发声像音乐)
        }
        scene_set_music_active(rhythm_gate_is_active());           // 告知场景层：当前是律动还是柔和呼吸
        scene_render(beat_now);                                   // 按当前场景渲染一帧并送出灯带数据
        if ((frame % TCFG_BEAT_LED_LOG_FRAMES) == 0) {            // 每15帧(0.5s)打印一次采集统计，联调用
            mic_capture_stats();                                  // 计算并打印RMS/峰峰值
        }
        frame++;                                                  // 帧计数递增
        now_ms += (100 / TCFG_BEAT_LED_FPS) * 10;                  // 毫秒时基累加：3tick×10ms=30ms/帧

        os_time_dly(100 / TCFG_BEAT_LED_FPS);                     // 按帧率休眠：30fps 对应 3 个 tick（30ms）
    }
}

 late_initcall(beat_led_init);                                     // 系统初始化完成后自动初始化灯效模块

#endif /* TCFG_BEAT_LED_ENABLE */
