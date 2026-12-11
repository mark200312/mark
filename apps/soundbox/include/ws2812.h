#ifndef WS2812_H
#define WS2812_H

#include "generic/typedef.h"

/*
 * WS2812 灯带驱动对外接口
 * 硬件：SPI1 DO -> IO_PORTB_03 -> 灯带 DIN
 * 注意：所有函数均不可在中断中调用（内部有阻塞式 SPI 发送）
 */
int  ws2812_init(void);                              // 初始化 SPI 并打开灯带驱动，0 成功，-1 失败
void ws2812_set_all(u8 r, u8 g, u8 b);               // 全部灯珠显示同一颜色，r/g/b 均为 0~255（氛围灯/全灯同色用）
void ws2812_set_one(u8 index, u8 r, u8 g, u8 b);     // 只点亮指定灯珠(index 从0开始)，其余熄灭（单灯定位/逐灯效果用）
void ws2812_set_frame(const u8 *rgb, u32 led_num);   // 整帧渲染：rgb 为每灯3字节(r,g,b)的数组，支持每颗灯不同颜色（FFT频谱可视化的数据输入接口）
u8   ws2812_is_ready(void);                          // 查询驱动是否已初始化完成，1 已就绪
u32  ws2812_get_spi_baud(void);                      // 获取 SPI 当前波特率，用于确认时钟变化后是否仍为 3MHz

#endif /* WS2812_H */
