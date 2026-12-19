#ifndef BEAT_LED_H
#define BEAT_LED_H

#include "generic/typedef.h"

/*
 * 拾音律动灯效：麦克风采集 + FFT 频谱 + 节拍检测 + 节奏门控
 * 本模块负责拾音分析与节拍判定，灯效画面由 scene_manager 统一渲染；
 * beat_led_get_fft_band() 供 scene_manager 读取各频段能量。
 * 注意：WS2812 数据发送为阻塞操作，禁止在中断中调用。
 */
int  beat_led_init(void);                                            // 初始化灯效模块（内部会初始化 WS2812 并创建灯效任务），0 成功
void beat_led_reset(void);                                           // 熄灯
u32  beat_led_get_fft_band(u8 idx);                                  // 读取最新一帧FFT指定频段能量(0~4)，越界返回0

#endif /* BEAT_LED_H */
