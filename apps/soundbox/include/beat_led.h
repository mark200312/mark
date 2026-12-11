#ifndef BEAT_LED_H
#define BEAT_LED_H

#include "generic/typedef.h"

/*
 * 拾音律动灯效（方案 B：全灯同色混合）
 * 输入为低/中/高三个频段的归一化能量（0~255）和节拍标志，
 * 模块内部负责颜色混合、节拍亮度包络与平滑，最终调用 WS2812 输出。
 * 注意：beat_led_update() 内部会阻塞发送灯带数据，禁止在中断中调用。
 */
int  beat_led_init(void);                                            // 初始化灯效模块（内部会初始化 WS2812），0 成功
void beat_led_update(u8 low, u8 mid, u8 high, u8 beat);              // 周期调用：更新三频段能量与节拍标志
void beat_led_reset(void);                                           // 清空颜色与包络并熄灯

#endif /* BEAT_LED_H */
