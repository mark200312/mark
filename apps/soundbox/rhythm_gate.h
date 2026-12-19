#ifndef RHYTHM_GATE_H
#define RHYTHM_GATE_H

#include "generic/typedef.h"

/*
 * 节奏门控：判断当前声音"是不是成节奏的音乐"
 * 职责：
 *   1. 稳态底噪跟踪（空调/风噪/发动机这类持续声被挡在门外）；
 *   2. 幅度门与幅度迟滞（弱声、持续音量不重复触发）；
 *   3. 节拍间隔(IOI)一致性判定（说话/拍桌/关门这类零散声音攒不出稳定节奏）；
 *   4. 超时回落（停歌后自动退回柔和呼吸）。
 * 设计：本模块只管"时间层面"的判定，能量层面（FFT/通量/阈值）由 beat_led.c 负责，
 *       两者串联：beat_detect() 给出 onset 候选，本模块决定这一拍是否算数。
 * 注意：全部接口只在灯效任务上下文调用，不需要加锁。
 */

void rhythm_gate_init(void);                                        /* 上电初始化：清空底噪、IOI 缓冲与状态 */

/*
 * 每帧调用一次（有新 FFT 帧时）
 * @param now_ms 当前毫秒时基，由调用方累加，必须单调递增
 * @param lowmid 当前鼓点带能量(b1+b2，125~500Hz)，底噪门与幅度迟滞均以此为参考
 * @param voice  当前人声带能量(b2+b3，250~1kHz)，保留参数，律动期间说话验证用
 * @param onset  1=本帧能量层判定为一次节拍候选
 * @param sustain_ok 1=最近1秒"响帧"占比≥门限(持续发声，像音乐)；0=断续/安静/敲桌/说话
 * @return       1=本帧允许灯带闪一下，0=不允许
 */
u8 rhythm_gate_process(u32 now_ms, u32 lowmid, u32 voice, u8 onset, u8 sustain_ok);

u8 rhythm_gate_is_active(void);                                     /* 查询当前是否处于"有稳定节奏"的律动状态 */
u32 rhythm_gate_get_noise_floor(void);                              /* 读取当前稳态底噪，供 beat_led 判定"响帧"(音乐持续性) */

#endif /* RHYTHM_GATE_H */
