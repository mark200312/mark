/*******************************************************************************
 * 文件名称：scene_manager.c
 * 功能描述：观景香薰灯 灯效场景状态机
 * 设计说明：
 *   1. 所有场景只往同一块 g_frame[] 里写 RGB 数据，最后由 scene_render() 统一
 *      ws2812_set_frame() 送出，避免各场景各发一次、重复占用 SPI。
 *   2. 输入只有两个：当前场景编号 + 本帧是否命中节拍(beat)，音频分析结果从
 *      beat_led_get_fft_band() 读取，本模块不参与 FFT 与节拍判定。
 *   3. 亮度、染色、脉冲全部用整数定点计算，不引入浮点，避免 MCU 软浮点开销。
 *   4. P0 阶段不读写 Flash，上电固定进入 TCFG_SCENE_DEFAULT（当前配置=3 观景律动）。
 * 注意事项：
 *   - scene_render() / scene_boot_animation() 内部会阻塞发送灯带数据（约0.8ms），
 *     禁止在中断中调用；
 *   - 本文件所有共享状态只在灯效任务上下文访问，无需加锁。
 ******************************************************************************/

#include "system/includes.h"                  // 基础类型、printf、os_time_dly 等系统接口
#include "app_config.h"                       // TCFG_SCENE_* / TCFG_BASE_* / 颜色等配置宏
#include "ws2812.h"                           // WS2812 灯带驱动接口
#include "beat_led.h"                         // beat_led_get_fft_band()：读取各频段能量
#include "scene_manager.h"                    // 本模块对外接口

#if TCFG_BEAT_LED_ENABLE

#define LED_NUM                 TCFG_WS2812_LED_NUM                     // 灯珠数量，直接取配置宏，保证与硬件一致
#define FRAME_MS                ((100 / TCFG_BEAT_LED_FPS) * 10)        // 单帧实际时长(ms)：任务按 100/FPS 个tick休眠，1tick=10ms
#define PULSE_ATTACK_X256       115                                     // 慢层能量上升系数(×1/256)：约50ms时间常数
#define PULSE_RELEASE_X256      48                                      // 慢层能量下降系数(×1/256)：约160ms时间常数，能量变小时底光更快收回

/* ---------------- 模块内部状态（只在灯效任务上下文访问） ---------------- */
static scene_id_t g_scene   = SCENE_SOFT_ON;                            // 当前场景，默认柔和常亮
static u32        g_color   = TCFG_COLOR_WARM;                          // 基础色(0xRRGGBB)，常亮/呼吸使用
static u8         g_bright  = TCFG_SCENE_SOLID_X100;                    // 常亮/呼吸的亮度上限(%)，可由 App 调整
static u8         g_frame[LED_NUM * 3];                                 // 15灯整帧RGB缓冲，每灯3字节
static u16        g_pulse_env;                                          // 节拍脉冲包络(0~TCFG_PULSE_GAIN_X100)
static u32        g_slow_e;                                             // 低中频能量的慢层(一阶低通结果)，用于底光缓动
static u32        g_e_peak;                                             // AGC峰值：快升慢降，用于把能量归一化到0~100
static u32        g_breath_ms;                                          // 呼吸相位累计(ms)
static u32        g_grad_ms;                                            // 渐变相位累计(ms)
static u32        g_hue_mdeg;                                           // 彩虹色相相位(毫度)：0~359999，累积形成流动
static color_mode_t g_color_mode;                                       // 当前颜色模式（仅观景律动使用）
static u8         g_music_active;                                       // 1=节奏门控判定有稳定节奏，走律动；0=走柔和呼吸
static u32        g_idle_ms;                                            // 柔和呼吸相位累计(ms)，与律动场景的相位互不干扰

/**
 * @brief  清空整帧缓冲（全部灯熄灭）
 * @param  无
 * @return 无
 * @note   只改内存，不发送；由 scene_render 统一送出
 */
static void frame_clear(void)
{
    for (u32 i = 0; i < LED_NUM * 3; i++) {                             // 遍历整帧45字节
        g_frame[i] = 0;                                                 // 全部写0=熄灭
    }
}

/**
 * @brief  用同一颜色填充整条灯带，并按百分比缩放亮度
 * @param  rgb 颜色 0xRRGGBB
 * @param  pct 亮度百分比 0~100
 * @return 无
 * @note   全环同色，适用于柔和常亮/呼吸/观景律动
 */
static void frame_fill(u32 rgb, u8 pct)
{
    u8 r = (u8)(((rgb >> 16) & 0xFF) * pct / 100);                       // 红分量按百分比缩放
    u8 g = (u8)(((rgb >> 8) & 0xFF) * pct / 100);                        // 绿分量按百分比缩放
    u8 b = (u8)((rgb & 0xFF) * pct / 100);                               // 蓝分量按百分比缩放
    for (u32 i = 0; i < LED_NUM; i++) {                                 // 遍历每颗灯
        g_frame[i * 3 + 0] = r;                                         // 写入红
        g_frame[i * 3 + 1] = g;                                         // 写入绿
        g_frame[i * 3 + 2] = b;                                         // 写入蓝
    }
}

/**
 * @brief  两色线性插值
 * @param  a 起始色 0xRRGGBB
 * @param  b 目标色 0xRRGGBB
 * @param  t 插值比例 0~100，0=a，100=b
 * @return 插值后的颜色
 * @note   逐通道线性插值，先不上HSV，避免复杂运算
 */
static u32 lerp_rgb(u32 a, u32 b, u8 t)
{
    s32 ar = (a >> 16) & 0xFF;                                          // 起始色红
    s32 ag = (a >> 8) & 0xFF;                                           // 起始色绿
    s32 ab = a & 0xFF;                                                  // 起始色蓝
    s32 br = (b >> 16) & 0xFF;                                          // 目标色红
    s32 bg = (b >> 8) & 0xFF;                                           // 目标色绿
    s32 bb = b & 0xFF;                                                  // 目标色蓝
    u8 r = (u8)(ar + (br - ar) * (s32)t / 100);                         // 红通道插值
    u8 g = (u8)(ag + (bg - ag) * (s32)t / 100);                         // 绿通道插值
    u8 bl = (u8)(ab + (bb - ab) * (s32)t / 100);                        // 蓝通道插值
    return ((u32)r << 16) | ((u32)g << 8) | bl;                          // 拼回0xRRGGBB
}

/**
 * @brief  简易色轮：把 0~255 的位置映射成彩虹色
 * @param  pos 色轮位置 0~255
 * @return 颜色 0xRRGGBB
 * @note   三段线性过渡 R→G→B→R，用于渐变场景
 */
static u32 color_wheel(u8 pos)
{
    if (pos < 85) {                                                     // 第一段：红→绿
        u8 up = (u8)(pos * 3);                                          // 上升分量
        u8 dn = (u8)(255 - pos * 3);                                    // 下降分量
        return ((u32)dn << 16) | ((u32)up << 8);                         // 红降绿升
    } else if (pos < 170) {                                             // 第二段：绿→蓝
        u8 p = (u8)(pos - 85);                                          // 段内偏移
        u8 up = (u8)(p * 3);                                            // 上升分量
        u8 dn = (u8)(255 - p * 3);                                      // 下降分量
        return ((u32)dn << 8) | (u32)up;                                 // 绿降蓝升
    } else {                                                            // 第三段：蓝→红
        u8 p = (u8)(pos - 170);                                         // 段内偏移
        u8 up = (u8)(p * 3);                                            // 上升分量
        u8 dn = (u8)(255 - p * 3);                                      // 下降分量
        return ((u32)up << 16) | (u32)dn;                                // 红升蓝降
    }
}

/**
 * @brief  柔和常亮渲染：全环同色，亮度取 g_bright
 * @param  无
 * @return 无
 */
static void render_solid(void)
{
    frame_fill(g_color, g_bright);                                      // 整环填充基础色
}

/**
 * @brief  呼吸渲染：亮度按三角波在 底光下限 ~ g_bright 之间缓慢起伏
 * @param  无
 * @return 无
 */
static void render_breath(void)
{
    g_breath_ms += FRAME_MS;                                            // 相位按真实帧时长推进
    u32 period = TCFG_BREATHE_PERIOD_MS;                                // 一个完整周期
    u32 ph = g_breath_ms % period;                                      // 周期内相位
    u32 half = period / 2;                                              // 半周期
    u32 tri = (ph < half) ? (ph * 100 / half)                           // 前半周期：0→100
                          : ((period - ph) * 100 / half);               // 后半周期：100→0
    u8 hi = g_bright;                                                   // 上限亮度
    u8 lo = TCFG_BASE_MIN_X100;                                         // 下限亮度
    u8 pct = (hi > lo) ? (u8)(lo + (u32)(hi - lo) * tri / 100) : hi;    // 映射到 下限~上限
    frame_fill(g_color, pct);                                           // 整环按当前亮度填充
}

/**
 * @brief  无音乐时的柔和呼吸渲染
 * @param  无
 * @return 无
 * @note   节奏门控判定"当前不是成节奏的音乐"时走这里：说话、清唱、导航、安静统统
 *         只做 8%~20% 的慢呼吸，不随单个音节闪，这就是商品货"清唱转柔和脉动而非熄灭"的效果。
 *         这里直接调用 frame_fill 做线性缩放，不走 gamma——否则 8% 被平方成 0.6%，肉眼几乎全黑。
 */
static void render_idle_breath(void)
{
    g_idle_ms += FRAME_MS;                                              // 相位按真实帧时长推进
    u32 period = TCFG_BREATHE_PERIOD_MS;                                // 一个完整周期
    u32 ph = g_idle_ms % period;                                        // 周期内相位
    u32 half = period / 2;                                              // 半周期
    u32 tri = (ph < half) ? (ph * 100 / half)                           // 前半周期：0→100
                          : ((period - ph) * 100 / half);               // 后半周期：100→0
    u8 lo = TCFG_IDLE_MIN_X100;                                         // 无音乐时的亮度下限
    u8 hi = TCFG_IDLE_MAX_X100;                                         // 无音乐时的亮度上限
    u8 pct = (hi > lo) ? (u8)(lo + (u32)(hi - lo) * tri / 100) : hi;    // 映射到 下限~上限
    frame_fill(g_color, pct);                                           // 整环按暖色弱光填充
}

/**
 * @brief  渐变渲染：整环同色，色相按周期缓慢轮转
 * @param  无
 * @return 无
 */
static void render_gradient(void)
{
    g_grad_ms += FRAME_MS;                                              // 相位按真实帧时长推进
    u32 pos = (g_grad_ms % TCFG_GRADIENT_PERIOD_MS) * 255                // 把周期相位映射到色轮0~255
              / TCFG_GRADIENT_PERIOD_MS;
    frame_fill(color_wheel((u8)pos), g_bright);                         // 整环填充当前色相
}

/**
 * @brief  把"感知亮度百分比"换算成"LED实际占空比百分比"
 * @param  pct 亮度百分比 0~100
 * @return 占空比百分比 0~100
 * @note   人眼对亮度近似平方感知，所以把亮度开方后再给占空比，
 *         低亮度段会被压暗、高亮度段差距被拉开，肉眼才觉得"变化明显"
 */
static u8 bright_to_duty(u8 pct)
{
    if (pct > 100) {                                                    // 越界保护
        pct = 100;
    }
#if TCFG_BRIGHT_GAMMA2_EN
    return (u8)((u16)pct * pct / 100);                                  // 平方换算：18%→3%，50%→25%，100%→100%
#else
    return pct;                                                         // 线性换算：亮度%直接等于占空比%
#endif
}

/**
 * @brief  彩虹环填充：15颗灯在色轮上均分，整体叠加一个基准色相
 * @param  hue_deg 整圈基准色相 0~359 度
 * @param  pct     整体亮度百分比 0~100，全环统一
 * @return 无
 * @note   本函数只负责把色相铺满整圈；色相怎么变由 render_music_pulse 按颜色模式决定
 */
static void frame_rainbow(u16 hue_deg, u8 pct)
{
    u8 duty = bright_to_duty(pct);                                       // 亮度换算成实际占空比(gamma校正)
    for (u32 i = 0; i < LED_NUM; i++) {                                 // 遍历每颗灯
        u16 h = (u16)(((u32)i * 360 / LED_NUM + hue_deg) % 360);         // 每颗灯在色轮上均分，再叠加基准色相
        u8 pos = (u8)(h * 255 / 360);                                    // 角度换算到色轮0~255
        u32 c = color_wheel(pos);                                        // 取该灯对应的色相
        if (TCFG_RAINBOW_SATURATION < 100) {                             // 饱和度低于100时向白色混合
            c = lerp_rgb(0xFFFFFF, c, TCFG_RAINBOW_SATURATION);          // 降低饱和度
        }
        g_frame[i * 3 + 0] = (u8)(((c >> 16) & 0xFF) * duty / 100);      // 红分量按占空比缩放
        g_frame[i * 3 + 1] = (u8)(((c >> 8) & 0xFF) * duty / 100);       // 绿分量按占空比缩放
        g_frame[i * 3 + 2] = (u8)((c & 0xFF) * duty / 100);              // 蓝分量按占空比缩放
    }
}

/**
 * @brief  观景律动渲染（主推场景）
 * @param  beat 1=本帧命中节拍，0=未命中
 * @return 无
 * @note   三层分离：
 *         颜色层——彩虹环，只随时间流动，不响应声音；
 *         慢层——低中频(125~500Hz)能量经一阶低通 + AGC峰值归一化，推动整体亮度在 下限~上限 之间变化；
 *         快层——节拍命中时整圈亮度叠加脉冲，随后按时间线性衰减。
 */
static void render_music_pulse(u8 beat)
{
    u32 e_low = beat_led_get_fft_band(1) + beat_led_get_fft_band(2);     // 低中频主能量(125~500Hz)，只用于控制亮度

    /* 慢层：一阶低通，上升快(约50ms)、下降约160ms，避免底光跟着抖 */
    if (e_low > g_slow_e) {                                             // 能量变大
        u32 d = (e_low - g_slow_e) * PULSE_ATTACK_X256 / 256;            // 上升步长
        g_slow_e += (d ? d : 1);                                         // 至少前进1，避免整数除法截断成0卡住
    } else if (g_slow_e > e_low) {                                      // 能量变小
        u32 d = (g_slow_e - e_low) * PULSE_RELEASE_X256 / 256;           // 下降步长
        g_slow_e -= (d ? d : 1);                                         // 至少回落1，保证静音时能归零
    }

    /* AGC峰值跟踪：能量变大时快速跟上，变小时缓慢回落，并保留下限防止静音时除零 */
    if (e_low > g_e_peak) {                                               // 能量超过当前峰值
        u32 d = (e_low - g_e_peak) * TCFG_BASE_PEAK_UP_X256 / 256;         // 上升步长
        g_e_peak += (d ? d : 1);                                          // 至少前进1，紧跟音乐
    } else if (g_e_peak > e_low) {                                        // 能量低于当前峰值
        u32 d = (g_e_peak - e_low) * TCFG_BASE_PEAK_DOWN_X256 / 256;       // 下降步长
        g_e_peak -= (d ? d : 1);                                          // 至少回落1，保持自适应
    }
    if (g_e_peak < TCFG_BASE_PEAK_FLOOR) {                                // 峰值下限兜底
        g_e_peak = TCFG_BASE_PEAK_FLOOR;
    }

    /* 归一化到0~100：只看"相对近期峰值有多响"，与麦克风绝对增益无关 */
    u32 e_norm = g_slow_e * 100 / g_e_peak;                               // 相对响度百分比
    if (e_norm > 100) {                                                   // 超限封顶
        e_norm = 100;
    }
    if (g_slow_e < TCFG_BASE_E_FLOOR) {                                   // 绝对噪声门：低于门限视为静音
        e_norm = 0;
    }

    /* 底光：把归一化能量线性映射到 下限~上限 */
    u32 base = TCFG_BASE_MIN_X100 +                                       // 底光下限
               (u32)(TCFG_BASE_MAX_X100 - TCFG_BASE_MIN_X100) * e_norm / 100; // 按响度百分比插值

    /* 快层：节拍脉冲，命中冲满，未命中按帧时长线性衰减 */
    if (beat) {                                                          // 本帧命中节拍
        g_pulse_env = TCFG_PULSE_GAIN_X100;                              // 脉冲包络直接拉满
    } else if (g_pulse_env > 0) {                                        // 未命中且还有余量
        u32 step = (u32)TCFG_PULSE_GAIN_X100 * FRAME_MS                  // 每帧衰减量
                   / TCFG_PULSE_DECAY_MS;
        if (step == 0) {                                                 // 防止衰减量为0导致永不消失
            step = 1;
        }
        g_pulse_env = (g_pulse_env > step) ? (u16)(g_pulse_env - step) : 0; // 递减并钳到0
    }

    /* 亮度合成：底光 + 脉冲，钳位到100% */
    u32 bright = base + g_pulse_env;                                     // 合成亮度
    if (bright > 100) {                                                  // 超过100%封顶
        bright = 100;
    }

    /* 颜色层：按当前颜色模式算出整圈基准色相，再交给 frame_rainbow 铺满整圈 */
    u32 speed = TCFG_HUE_SPEED_BASE;                                      // 本帧色相推进速度(度/秒)
    u16 hue_deg = 0;                                                      // 本帧整圈基准色相(度)
    u8  advance = 1;                                                      // 是否按时间推进色相

    switch (g_color_mode) {                                               // 按颜色模式计算色相
        case COLOR_MODE_SOLID:                                            // 纯色模式
            frame_fill(g_color, (u8)bright);                              // 整圈填充基础色
            return;                                                       // 纯色不参与色相推进
        case COLOR_MODE_SPECTRUM_TINT: {                                  // 频谱染色：低频暖红→高频冷蓝
            u32 treble = beat_led_get_fft_band(3) + beat_led_get_fft_band(4); // 高频能量(500~2kHz)
            u32 ratio = treble * 100 / (e_low + treble + 1);              // 高频占比(%)，+1防止除零
            hue_deg = (u16)(20 + ratio * 240 / 100);                      // 占比映射到20~260度：暖红→冷蓝
            advance = 0;                                                  // 染色是定位式，不累积推进
            break;
        }
        case COLOR_MODE_ENERGY_SPEED:                                     // 能量变速：越响转越快 + 节拍冲量
            speed = TCFG_HUE_SPEED_BASE + e_norm * TCFG_HUE_SPEED_GAIN / 100; // 转速随能量线性提升
            if (beat) {                                                   // 命中节拍
                g_hue_mdeg += (u32)TCFG_HUE_BEAT_BOOST * 1000;             // 额外冲一下色相
            }
            break;
        case COLOR_MODE_BEAT_HUE:                                         // 节拍换色 + 能量变速（默认）
            if (beat) {                                                   // 命中节拍
                g_hue_mdeg += (u32)TCFG_BEAT_HUE_STEP * 1000;              // 色相跳一格，节奏感最强
            }
            speed = TCFG_HUE_SPEED_BASE + e_norm * TCFG_HUE_SPEED_GAIN / 100; // 越响转得越快
            break;
        default:                                                          // 匀速彩虹：只按基础速度流转
            break;
    }

    if (advance) {                                                        // 需要随时间推进的模式
        g_hue_mdeg = (g_hue_mdeg + speed * FRAME_MS) % 360000;            // 按帧时长推进，满一圈回绕(毫度)
        hue_deg = (u16)(g_hue_mdeg / 1000);                               // 毫度换算成角度
    }
    frame_rainbow(hue_deg, (u8)bright);                                   // 整圈铺满彩虹，亮度由音乐决定
}

/**
 * @brief  初始化场景状态机
 * @param  无
 * @return 无
 * @note   调用时机：灯效任务启动时、上电动画之前；P0 阶段只载入默认值
 */
void scene_init(void)
{
    g_scene = (scene_id_t)TCFG_SCENE_DEFAULT;                            // 载入上电默认场景
    if (g_scene >= SCENE_MAX) {                                          // 配置越界时兜底
        g_scene = SCENE_SOFT_ON;
    }
    g_color  = TCFG_COLOR_WARM;                                          // 基础色复位为暖色
    g_bright = TCFG_SCENE_SOLID_X100;                                    // 亮度复位为常亮配置值
    g_pulse_env = 0;                                                     // 脉冲包络清零
    g_slow_e = 0;                                                        // 慢层能量清零
    g_e_peak = TCFG_BASE_PEAK_FLOOR;                                     // AGC峰值复位到下限
    g_breath_ms = 0;                                                     // 呼吸相位清零
    g_grad_ms = 0;                                                       // 渐变相位清零
    g_hue_mdeg = 0;                                                      // 彩虹色相相位清零
    g_color_mode = (color_mode_t)TCFG_COLOR_MODE_DEFAULT;                 // 载入默认颜色模式
    if (g_color_mode >= COLOR_MODE_MAX) {                                 // 配置越界时兜底
        g_color_mode = COLOR_MODE_RAINBOW;
    }
    g_music_active = 0;                                                  // 上电先按"无音乐"处理，走柔和呼吸等节奏门控判定
    g_idle_ms = 0;                                                       // 柔和呼吸相位清零
    frame_clear();                                                       // 整帧清零，避免残影
    printf("[scene] init, default=%d\n", (int)g_scene);                  // 打印初始场景，便于联调确认
}

/**
 * @brief  上电流水渐亮动画
 * @param  无
 * @return 无
 * @note   15颗灯从 LED0 依次点亮到 LED14，总时长约 TCFG_BOOT_ANIM_MS；
 *         内部 os_time_dly 会阻塞灯效任务，但此时主循环尚未开始，无影响。
 */
void scene_boot_animation(void)
{
    if (!ws2812_is_ready()) {                                            // 驱动未就绪则跳过，避免写空句柄
        return;
    }
    u32 step_tick = TCFG_BOOT_ANIM_MS / LED_NUM / 10;                     // 每颗灯间隔的tick数(1tick=10ms)
    if (step_tick == 0) {                                                // 至少1个tick，避免0延时
        step_tick = 1;
    }
    u16 br = TCFG_SCENE_SOLID_X100;                                      // 动画亮度取常亮亮度，避免刺眼
    u8 r = (u8)(((TCFG_COLOR_WARM >> 16) & 0xFF) * br / 100);             // 暖色红分量按亮度缩放
    u8 g = (u8)(((TCFG_COLOR_WARM >> 8) & 0xFF) * br / 100);              // 暖色绿分量按亮度缩放
    u8 b = (u8)((TCFG_COLOR_WARM & 0xFF) * br / 100);                     // 暖色蓝分量按亮度缩放

    frame_clear();                                                       // 动画从全灭开始
    for (u8 i = 0; i < LED_NUM; i++) {                                   // 依次点亮 LED0 → LED14
        g_frame[i * 3 + 0] = r;                                          // 本颗灯红
        g_frame[i * 3 + 1] = g;                                          // 本颗灯绿
        g_frame[i * 3 + 2] = b;                                          // 本颗灯蓝
        ws2812_set_frame(g_frame, LED_NUM);                              // 送出一帧，形成流水效果
        os_time_dly(step_tick);                                          // 停一拍再点下一颗
    }
}

/**
 * @brief  切换场景
 * @param  id 目标场景编号
 * @return 无
 * @note   非法编号直接忽略；切换时清零脉冲与整帧，避免残留上一场景的画面
 */
void scene_set(scene_id_t id)
{
    if (id >= SCENE_MAX) {                                               // 越界编号忽略
        return;
    }
    if (id == g_scene) {                                                 // 重复设置直接返回
        return;
    }
    g_scene = id;                                                        // 记录新场景
    g_pulse_env = 0;                                                     // 脉冲清零
    g_slow_e = 0;                                                        // 慢层清零
    frame_clear();                                                       // 整帧清零，防止切场景残留
    printf("[scene] switch to %d\n", (int)id);                           // 打印切换日志，便于联调
}

/**
 * @brief  获取当前场景
 * @param  无
 * @return 当前场景编号
 */
scene_id_t scene_get(void)
{
    return g_scene;                                                      // 返回当前场景
}

/**
 * @brief  设置观景律动的颜色模式
 * @param  mode 颜色模式
 * @return 无
 */
void scene_set_color_mode(color_mode_t mode)
{
    if (mode >= COLOR_MODE_MAX) {                                        // 越界忽略
        return;
    }
    g_color_mode = mode;                                                 // 记录新模式，下一帧生效
    printf("[scene] color_mode=%d\n", (int)mode);                        // 打印切换日志，便于联调
}

/**
 * @brief  获取当前颜色模式
 * @param  无
 * @return 当前颜色模式
 */
color_mode_t scene_get_color_mode(void)
{
    return g_color_mode;                                                 // 返回当前颜色模式
}

/**
 * @brief  设置基础色
 * @param  rgb 颜色 0xRRGGBB
 * @return 无
 */
void scene_set_color(u32 rgb)
{
    g_color = rgb;                                                       // 更新基础色，下一帧生效
}

/**
 * @brief  设置常亮/呼吸亮度上限
 * @param  pct 0~100
 * @return 无
 */
void scene_set_brightness(u8 pct)
{
    g_bright = (pct > 100) ? 100 : pct;                                  // 钳位到0~100
}

/**
 * @brief  告知场景层当前是否处于律动状态
 * @param  on 1=节奏门控判定有稳定节奏，0=没有
 * @return 无
 * @note   只有成节奏的音乐才让灯带"律动"；说话/拍桌/关门等零散声音会落到柔和呼吸，
 *         从根上解决"只要有声音就闪"的问题。
 */
void scene_set_music_active(u8 on)
{
    g_music_active = on ? 1 : 0;                                         // 记录状态，下一帧生效
}

/**
 * @brief  场景渲染主入口：按当前场景生成一帧并送出
 * @param  beat 1=本帧命中节拍，0=未命中
 * @return 无
 * @note   周期调用(灯效任务每帧一次)；内部阻塞发送，禁止在中断中调用
 */
void scene_render(u8 beat)
{
    if (!ws2812_is_ready()) {                                            // 驱动未就绪不操作硬件
        return;
    }
    switch (g_scene) {                                                   // 按当前场景分发渲染
        case SCENE_OFF:                                                 // 关灯
            frame_clear();                                              // 整帧清零
            break;
        case SCENE_SOFT_ON:                                             // 柔和常亮
            render_solid();                                             // 全环同色低亮度
            break;
        case SCENE_BREATH:                                              // 慢呼吸
            render_breath();                                            // 亮度周期起伏
            break;
        case SCENE_GRADIENT:                                            // 缓慢色彩渐变
            render_gradient();                                          // 色相缓慢轮转
            break;
        case SCENE_MUSIC_PULSE:                                         // 观景律动(主推)
            if (g_music_active) {                                       // 节奏门控确认有稳定节奏
                render_music_pulse(beat);                               // 彩虹环+能量亮度+节拍脉冲
            } else {                                                    // 没有稳定节奏：说话/清唱/安静/零散声响
                render_idle_breath();                                   // 只做弱光慢呼吸，不随单个音节闪
            }
            break;
        default:                                                        // 异常场景兜底
            frame_clear();                                              // 按关灯处理
            break;
    }
    ws2812_set_frame(g_frame, LED_NUM);                                  // 统一送出整帧，只发一次
}

#endif /* TCFG_BEAT_LED_ENABLE */
