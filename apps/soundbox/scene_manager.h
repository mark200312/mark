#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H

#include "generic/typedef.h"

/*
 * 观景香薰灯：灯效场景状态机
 * 职责：维护当前场景、基础色、亮度，并每帧把整条灯带的 RGB 帧推给 WS2812。
 * 设计：所有场景只往同一块 g_frame[45] 里写数据，最后统一 ws2812_set_frame() 送出，
 *       避免各场景各发一次导致重复占 SPI。
 * 注意：scene_render() 内部会阻塞发送灯带数据，禁止在中断中调用。
 */

/* 灯效场景编号：数值用于上电默认场景配置，不要随意调整已定义顺序 */
typedef enum {
    SCENE_SOFT_ON = 0,      /* 柔和常亮：全环同色低亮度（上电默认场景由 TCFG_SCENE_DEFAULT 决定，当前=3 观景律动） */
    SCENE_BREATH,           /* 慢呼吸：整环同色，亮度按周期缓慢起伏 */
    SCENE_GRADIENT,         /* 缓慢色彩渐变：整环同色，色相缓慢轮转 */
    SCENE_MUSIC_PULSE,      /* 观景律动：主推场景，整体亮度随声音起伏 + 节拍脉冲 + 轻微高频染色 */
    SCENE_OFF,              /* 关灯：全部熄灭 */
    SCENE_MAX               /* 场景总数，仅用于边界判断，不是有效场景 */
} scene_id_t;

/* 颜色模式：仅在 SCENE_MUSIC_PULSE（观景律动）下生效，决定整圈颜色怎么变 */
typedef enum {
    COLOR_MODE_RAINBOW = 0,     /* 匀速彩虹：只按时间流转，与音乐无关 */
    COLOR_MODE_BEAT_HUE,        /* 节拍换色 + 能量变速（默认）：鼓点色相跳一格，越响转越快 */
    COLOR_MODE_ENERGY_SPEED,    /* 能量变速：越响转越快，鼓点再推一把，不做跳色 */
    COLOR_MODE_SPECTRUM_TINT,   /* 频谱染色：低频偏暖红、高频偏冷蓝，随音色冷暖变化 */
    COLOR_MODE_SOLID,           /* 纯色：整圈使用基础色 */
    COLOR_MODE_MAX              /* 模式总数，仅用于边界判断 */
} color_mode_t;

void scene_init(void);                        /* 初始化场景状态机（P0 阶段只载入默认值，不读写 Flash） */
void scene_boot_animation(void);              /* 上电流水渐亮动画，结束后由主循环接管渲染 */
void scene_set(scene_id_t id);                /* 切换场景，非法编号被忽略 */
scene_id_t scene_get(void);                   /* 获取当前场景编号 */
void scene_render(u8 beat);                   /* 周期调用：按当前场景渲染一帧并送出；beat=1 表示本帧命中节拍 */
void scene_set_music_active(u8 on);           /* 告知场景层当前是否有稳定节奏：0=走柔和呼吸，1=走律动 */
void scene_set_color(u32 rgb);                /* 设置基础色，0xRRGGBB */
void scene_set_brightness(u8 pct);            /* 设置常亮/呼吸场景的亮度上限，0~100 */
void scene_set_color_mode(color_mode_t mode); /* 设置观景律动的颜色模式，非法值被忽略 */
color_mode_t scene_get_color_mode(void);      /* 获取当前颜色模式 */

#endif /* SCENE_MANAGER_H */
