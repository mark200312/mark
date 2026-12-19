#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "sdk_config.h"
#include "audio_cvp_def.h"
#include "audio_def.h"
#include "rcsp_define.h"



#define ENABLE_THIS_MOUDLE					1
#define DISABLE_THIS_MOUDLE					0

#define ENABLE								1
#define DISABLE								0


/*
 * 系统打印总开关
 */

#define CONFIG_DEBUG_ENABLE TCFG_DEBUG_UART_ENABLE


#if CONFIG_DEBUG_ENABLE
#define LIB_DEBUG    1
#define CONFIG_DEBUG_LIB(x)         (x & LIB_DEBUG)
#else
#define LIB_DEBUG    0
#define CONFIG_DEBUG_LIB(x)         (x & LIB_DEBUG)
#define CONFIG_DEBUG_LITE_ENABLE    0//轻量级打印开关, 默认关闭
#endif


#define TCFG_DEV_MANAGER_ENABLE                   1
#define CONFIG_FATFS_ENABLE                       1

//*********************************************************************************//
//                          文件系统相关配置                                       //
//*********************************************************************************//
#define SDFILE_DEV				"sdfile"

#define LIB_SUPPORT_MULTI_SECTOER_READ  0 //对应配合库修改是否一次性多sector读
#if LIB_SUPPORT_MULTI_SECTOER_READ
#define MAX_READ_LEN 8192
#endif


#define STYLE_JL_WTACH              (1)//彩屏demo
#define STYLE_JL_SOUNDBOX           (2)//点阵屏和彩屏
#define STYLE_JL_CHARGE             (3)//点阵屏充电仓
#define STYLE_JL_LED7               (4)//led7
#define STYLE_UI_SIMPLE             (5)//没有ui框架
#define STYLE_JL_SOUNDBAR           (6)//soundbar点阵屏

//*********************************************************************************//
//                               WS2812灯带配置                                     //
//*********************************************************************************//
#define TCFG_WS2812_ENABLE          1        //WS2812灯带总开关
#define TCFG_WS2812_SPI_DEV         1        //使用硬件SPI1，DO已配置到IO_PORTB_03
#define TCFG_WS2812_SPI_BAUD        3000000  //SPI时钟3MHz：3M/4位编码=750kbps≈手册800kbps；T0H=333ns/T1H=667ns/T0L=1000ns/T1L=667ns四项全落手册容差内；boot192M(÷64)与空闲24M(÷8)均整除，Ts恒为333.33ns零漂移
#define TCFG_WS2812_LED_NUM         15      //灯珠数量：实际15颗

//*********************************************************************************//
//                          拾音律动灯效配置                                        //
//*********************************************************************************//
#define TCFG_BEAT_LED_ENABLE        1        //灯效模块总开关(拾音采集+FFT+节拍检测+场景渲染)
#define TCFG_BEAT_LED_FPS           30       //灯效刷新帧率，配合音频分析帧率使用
#define TCFG_BEAT_LED_TASK_PRIO     2        //灯效任务优先级(数值越大越高)：2低于jlstream/btstack(3)、btctrler(4)、音频子线程(5)，点灯不抢音频
#define TCFG_BEAT_LED_TASK_STACK    1024      //灯效任务栈，单位u32字(不是字节)：1024字=4KB
#define TCFG_BEAT_LED_LOG_FRAMES    15       //采集统计日志打印间隔(帧)：15帧=0.5s

//*********************************************************************************//
//                     PG8(MIC2/ADC2) 拾音采集与频谱分析配置                        //
//*********************************************************************************//
#define TCFG_BEAT_MIC_SAMPLE_RATE       16000 //采集采样率(Hz)：总扫描率，单通道=16k/4槽=4kHz
#define TCFG_BEAT_MIC_ADC_GAIN          17    //模拟增益档位0~19(步进2dB，17=+26dB约20倍)：比原14档再放大2倍，解决手机半音量/小音量音乐进不去
#define TCFG_BEAT_MIC_FRAME_STRIDE      4     //ADC回调每帧的通道槽数(实测MIC2在槽0，其余3槽为未接通道)，按此步长抽取本通道
#define TCFG_BEAT_MIC_IRQ_POINTS        128   //每次ADC中断采样点数：128点@16k=8ms一次中断
#define TCFG_BEAT_MIC_BUF_NUM           2     //采样缓冲块数(乒乓)
#define TCFG_BEAT_FFT_POINTS            256   //FFT点数：256点@4kHz单通道=64ms窗，频率分辨率15.625Hz
#define TCFG_BEAT_WIN_FRAMES            16    //自适应阈值滑窗长度(FFT帧数)：4kHz下256点≈64ms/帧，16帧≈1秒
#define TCFG_BEAT_THRESHOLD_X100        110   //节拍阈值=滑窗平均通量×该值/100，从1.0抬到1.1，配合人声否决挡掉说话的零散小通量
#define TCFG_BEAT_MIN_THRESHOLD         35    //阈值下限：保持35，正常音量鼓点flux常30~50，太低会让鼓点进不去
#define TCFG_BEAT_REFRACTORY            4     //命中后不应期(FFT帧数)：4帧≈256ms，原3帧(192ms)挡不住200~250ms的重复触发，导致间隔序列里混进大量半拍
#define TCFG_BEAT_VOICE_REJECT_X100     160   //人声否决-通量比：人声带通量 > 检测带通量×160% 才判为说话(原主力判据)
#define TCFG_BEAT_VOICE_KICK_RATIO_X100 100  //人声否决-能量比：从120收紧到100(voice>kick)；说话voice/kick稳定1.2~2.5必触发，环境声≈1.0也触发，音乐底鼓0.3~0.5不触发
#define TCFG_IMPACT_REJECT_EN            1    //机械冲击否决总开关：挡敲桌/拍打/摔落这类低频瞬态(声学上与底鼓同源，只能靠过载+次声峰特征筛掉)
#define TCFG_IMPACT_PP_MAX                0   //冲击否决-过载门：0=关闭。增益14(+20dB)下外界音乐pp就有15000~32000，旧的8000门限把音乐全判成拍打(实测每帧IMPACT-REJECT)；只保留次声峰判据
#define TCFG_IMPACT_SUBSONIC_MAG          0   //冲击否决-次声峰门：0=关闭。bin1~2(15~31Hz)的150~330幅值实为50Hz工频在矩形窗下的频谱泄漏，原门限150把大量安静帧误判成拍桌

//*********************************************************************************//
//              节奏门控（商品货逻辑：只有成节奏的音乐才律动）                        //
//*********************************************************************************//
#define TCFG_RHYTHM_MIN_MS              240   //节拍间隔下限(ms)：从250降到230，允许480ms/2=240ms的折算结果通过；说话音节间隔仍大多<230ms被挡，安全边界足够
#define TCFG_RHYTHM_MAX_MS              1000  //入场节拍间隔上限(ms)：说话词间停顿/换气常>1000ms会被判超界，仍留足慢歌空间
#define TCFG_RHYTHM_ACTIVE_MAX_MS       2000  //律动中间隔上限(ms)：间奏/轻乐句拍点稀疏(实测770/1052/1092/1798ms)，仍按1000判超界会连续miss清缓冲→4.5秒无合法间隔误退(日志mxsll3r4 22:24.492)；放宽到2000，入场仍严格1000
#define TCFG_RHYTHM_MIN_CNT             6     //稳定节拍间隔数量：从6降到5(连续6次命中才进)，配合FOLD放宽后入场更快(~2.8秒)
#define TCFG_RHYTHM_WIN                 6     //节拍间隔环形缓冲长度：只保留最近6个间隔
#define TCFG_RHYTHM_JITTER_X100         50    //间隔波动容限(%)：从40提到50，密集切分鼓点音乐(IOI=570/360/900/600/870/480)折算后波动40.6%，40%刚好被挡在门外；50%能过，随机敲桌仍过不了
#define TCFG_RHYTHM_FOLD_EN             1     //间隔折算开关：维持1，容忍音乐漏检/变奏导致的半拍/倍拍
#define TCFG_RHYTHM_FOLD_MAX            3     //最大折算倍数：维持3，容忍3倍间隔(如270/810)折算回1拍
#define TCFG_RHYTHM_FOLD_TOL_X100       30    //折算容限(%)：从15提到30，570vs720差21%、870vs720差21%之前折不回导致进不去；30%能把这些正常切分折算回1拍
#define TCFG_RHYTHM_REARM_X100          70    //幅度迟滞恢复阈值(%)：能量回落到上次触发值的70%以下才允许下一拍，防止持续响度连成一片闪
#define TCFG_RHYTHM_REARM_MS            200   //迟滞兜底恢复(ms)：距上次命中超过该时间无条件重新武装，防止低幅度命中后门限卡在70%以下永不恢复
#define TCFG_RHYTHM_STALE_MS            4000  //音乐停止判定(ms)：律动期间连续4秒平滑能量低于"音乐确认门"就退出(实际含0.5秒平滑衰减约4~5秒内必退)
#define TCFG_RHYTHM_STALE_K_X10         16    //音乐确认门(×0.1=×1.6)：从1.8降到1.6，音乐轻乐句env=95 vs fl=52×1.6=83留足余量不误退；环境噪声(≈1×底噪)过不了，且停后节奏判据仍会4.5秒兜底退出
#define TCFG_RHYTHM_ENV_WIN             8     //平滑能量窗口(FFT帧)：8帧≈0.5秒，抗单帧尖峰(敲一下/关门抬不动平均值)
#define TCFG_RHYTHM_VOICE_VET_EN        0     //律动期间说话验证开关：默认关闭——实测明亮/带人声音乐 voice(b2+b3)常>lowmid(b1+b2)，vbm累计到1152ms会误退正在播放的音乐；说话退出改由 sustain_ok(持续发声占比)判据负责
#define TCFG_RHYTHM_VOICE_VET_MS        3000  //说话特征累计时长门限(ms)：仅开关打开时生效
#define TCFG_RHYTHM_SPEECH_WIN          16    //入场人声占比滑窗长度(FFT帧)：16帧≈1秒
#define TCFG_RHYTHM_SPEECH_VOICE_X100   70    //入场人声占比否决门限(%)：最近1秒voice(b2+b3)>lowmid(b1+b2)帧占比≥70%判为说话不让进；音乐实测~32%，说话~70~90%；只在入场检查不影响律动中
#define TCFG_RHYTHM_SPEECH_LOW_X100     65    //低频独占帧判定门限(%)：voice(b2+b3) < lowmid(b1+b2)×65% 判为"低频独占"(人声低频为主)；从55提到65，日志mxsmd08s说话voice/lowmid在0.4~0.65之间晃，55%时sl只有50~68导致拦不住也退不掉，65%后实测~90%帧命中
#define TCFG_RHYTHM_SPEECH_LOW_RATIO_X100 75  //低频独占门限(%)：最近1秒低频独占帧占比≥75%判为说话；入场用它否决进入，律动中用它触发退出
#define TCFG_RHYTHM_SPEECH_EXIT_EN      1     //律动期间低频独占说话退出开关：音乐停后大声说话(日志mxsm12u8 04:40停后sl=75~100持续25秒才退)，占比≥75%持续4秒→退出
#define TCFG_RHYTHM_SPEECH_EXIT_MS      4000  //律动期间说话退出持续时长(ms)：4秒，音乐停后说话4~5秒内退出
#define TCFG_RHYTHM_NO_RHYTHM_EXIT_EN   1     //律动期间节奏性退出开关：连续4秒无合法节拍间隔或间隔持续不稳定→退出；配合"忽略<230ms假拍+折算容限30%+波动50%"，音乐轻乐句也能保持稳定不误退，而说话/噪音/敲桌退不掉能量判据的由它兜住
#define TCFG_RHYTHM_NO_RHYTHM_MS        4500  //节奏不稳/无合法间隔持续时长门限(ms)：设4.5秒，音乐轻乐句里合法间隔最长间隔实测3.6秒(留余量不误退)，停后4.5秒内必退
#define TCFG_RHYTHM_IOI_MISS_MAX        3     //连续IOI超界容忍次数：从硬编码2提到3，间奏/漏检多一次机会不立刻清缓冲；说话/敲桌本来就攒不到6个稳定间隔，清不清缓冲不影响入场拦截
#define TCFG_MUSIC_SUSTAIN_EN           1     //音乐持续性判据：靠"能量是否持续高于底噪"区分持续音乐与敲桌/关门/说话，能量层最有效的一招
#define TCFG_MUSIC_SUSTAIN_GATE_AFTER_ACTIVE_EN 1  //律动期间sustain放行：入场时sustain挡敲桌/说话误入(保留)，一旦进入律动状态，时间层已接管节奏判定，能量层不再卡onset；否则间奏/稀疏鼓点会同时触发sustain掉→onset断→ioi_clear→stale跑到→退出，两层锁死导致刚进就退
#define TCFG_MUSIC_SUSTAIN_WIN          16    //持续性统计窗口(FFT帧)：16帧≈1秒，正好覆盖两三个节拍周期
#define TCFG_MUSIC_SUSTAIN_X100         80    //响帧占比门限(%)：音乐持续发声≥80%，敲桌/关门<20%，说话停顿多约60~75%
#define TCFG_MUSIC_LOUD_K_X10           15    //"响帧"定义-相对门：本帧能量 > 底噪×1.5(×10定点)
#define TCFG_MUSIC_LOUD_MIN             90    //"响帧"定义-绝对下限：从100降到90；之前100让音乐间奏kick=85-99都不算响帧→sustain_ok恒0；降到90后音乐间奏能过，说话kick≈80-90仍在边缘，配合能量比否决双保险
#define TCFG_NOISE_FLOOR_K_X10          25    //稳态噪声门倍数(×0.1)：入场阶段能量需超过底噪2.5倍才允许计入节拍(挡环境声/敲桌)
#define TCFG_RHYTHM_ACTIVE_GATE_K_X10   15    //律动期间幅度门倍数(×0.1)：从2.5降到1.5，音乐变轻的乐句kick=94~136(<2.5×fl=130被挡光)能继续计入节拍；实测fl=52时1.5×=78，轻乐句94+都能过
#define TCFG_NOISE_FLOOR_DOWN_SHIFT     1     //底噪下跟速度(右移1位=÷2)：能量低于底噪时快速跟随下行
#define TCFG_NOISE_FLOOR_UP_SHIFT       6     //底噪上爬速度(右移6位=÷64)：能量高于底噪时极慢上爬，避免被音乐抬高

//*********************************************************************************//
//                        观景香薰灯效：场景状态机配置                                //
//*********************************************************************************//
#define TCFG_SCENE_DEFAULT              3     //上电默认场景：0=柔和常亮，1=呼吸，2=渐变，3=观景律动，4=关灯（当前无按键，固定进观景律动）
#define TCFG_BOOT_ANIM_MS               2000  //上电流水渐亮动画总时长(ms)：15颗灯依次点亮
#define TCFG_SCENE_SOLID_X100           30    //柔和常亮场景亮度(%)：30%=约76/255，现场按需调
#define TCFG_IDLE_MIN_X100              15     //无音乐时柔和呼吸的亮度下限(%)：直接线性占空比，不做gamma压缩，否则几乎全黑
#define TCFG_IDLE_MAX_X100              30    //无音乐时柔和呼吸的亮度上限(%)：放大一点让呼吸肉眼可见，便于确认灯没卡死
#define TCFG_BASE_MIN_X100              30    //观景律动底光下限(%)：安静时的最低基础亮度
#define TCFG_BASE_MAX_X100              100   //观景律动底光上限(%)：声音最响时底光能到的最高值
#define TCFG_BRIGHT_GAMMA2_EN           1     //亮度gamma开关：1=亮度做平方(视觉线性、低亮更暗、高低差距更明显)，0=线性占空比
#define TCFG_BASE_E_FLOOR               60    //绝对噪声门：随ADC增益+20dB同比放大10倍(原6)，低于该值视为静音
#define TCFG_BASE_PEAK_FLOOR            160   //AGC峰值下限：随ADC增益同比放大10倍(原16)，防止安静时归一化爆表
#define TCFG_BASE_PEAK_UP_X256          64    //AGC峰值上升系数(×1/256)：能量变大时快速跟上
#define TCFG_BASE_PEAK_DOWN_X256        16    //AGC峰值下降系数(×1/256)：约0.5秒时间常数，声音变小后亮度回落更跟手(原8约1秒，听感拖)
#define TCFG_PULSE_GAIN_X100            80    //节拍脉冲亮度增量(%)：命中节拍时在底光上额外叠加
#define TCFG_PULSE_DECAY_MS             180   //节拍脉冲衰减时间(ms)：鼓点拖尾更短更利落(原320偏长)
#define TCFG_BREATHE_PERIOD_MS          4000  //呼吸场景一个完整明暗周期(ms)
#define TCFG_GRADIENT_PERIOD_MS         12000 //渐变场景一个完整色轮周期(ms)
#define TCFG_RAINBOW_SATURATION         100   //彩虹饱和度(%)：100=最艳，降低会发白
#define TCFG_BEAT_HUE_STEP              90    //节拍换色：每个鼓点色相跳变角度(度)
#define TCFG_HUE_SPEED_BASE             10    //彩虹基础转速(度/秒)：10≈36秒转一圈
#define TCFG_HUE_SPEED_GAIN             150   //满能量时额外增加的转速(度/秒)：越响转得越快
#define TCFG_HUE_BEAT_BOOST             20    //能量变速模式下，命中节拍时额外的色相冲量(度)
#define TCFG_COLOR_MODE_DEFAULT         1     //默认颜色模式：0=匀速彩虹 1=节拍换色+能量变速 2=能量变速 3=频谱染色 4=纯色
#define TCFG_COLOR_WARM                 0xFF7A18 //暖色(橙)：上电动画与纯色/呼吸场景的基调色

#define NO_CONFIG_PORT						(-1)


//*********************************************************************************//
//                                  BREDR && BLE配置                               //
//*********************************************************************************//
#if !TCFG_APP_BT_EN
#undef TCFG_BT_BACKGROUND_ENABLE
#define TCFG_BT_BACKGROUND_ENABLE   0
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SOURCE_EN | LE_AUDIO_UNICAST_SINK_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
#undef TCFG_BT_SUPPORT_HFP
#undef TCFG_BT_SUPPORT_AVCTP
#undef TCFG_BT_SUPPORT_A2DP
#undef TCFG_BT_SUPPORT_HID
#undef TCFG_BT_SUPPORT_SPP
#undef TCFG_BT_SUPPORT_PNP
#undef TCFG_BT_SUPPORT_PBAP
#define TCFG_BT_SUPPORT_HFP 0x0 //HFP
#define TCFG_BT_SUPPORT_AVCTP 0x0 //AVRCP
#define TCFG_BT_SUPPORT_A2DP 0x0 //A2DP
#define TCFG_BT_SUPPORT_HID 0x0 //HID
#define TCFG_BT_SUPPORT_SPP 0x0 //SPP
#define TCFG_BT_SUPPORT_PNP 0x0 //PNP
#endif
#endif

#ifndef TCFG_USER_EMITTER_ENABLE
#define TCFG_USER_EMITTER_ENABLE				DISABLE_THIS_MOUDLE
#endif

//*********************************************************************************//
//                                  AI配置                                       //
//*********************************************************************************//
#define    RCSP_MODE_EN             (1 << 0)
#define    TRANS_DATA_EN            (1 << 1)
#define    LL_SYNC_EN               (1 << 2)
#define    TUYA_DEMO_EN             (1 << 3)
#define    ANCS_CLIENT_EN           (1 << 4)
#define    GFPS_EN                  (1 << 5)
#define    REALME_EN                (1 << 6)
#define    TME_EN                   (1 << 7)
#define    DMA_EN                   (1 << 8)
#define    GMA_EN                   (1 << 9)
#define    MMA_EN                   (1 << 10)
#define    FMNA_EN                  (1 << 11)
#define    SWIFT_PAIR_EN            (1 << 12)
#define    HONOR_EN                 (1 << 13)
#define    ONLINE_DEBUG_EN          (1 << 14)
#define    CUSTOM_DEMO_EN           (1 << 15)   // 第三方协议的demo，用于示例客户开发自定义协议
#define    MULTI_CLIENT_EN          (1 << 16)

#if TCFG_THIRD_PARTY_PROTOCOLS_ENABLE
#define THIRD_PARTY_PROTOCOLS_SEL  TCFG_THIRD_PARTY_PROTOCOLS_SEL
#else
#define THIRD_PARTY_PROTOCOLS_SEL  0
#define TCFG_THIRD_PARTY_PROTOCOLS_SEL 0 // 第三方协议选择
#endif

#if THIRD_PARTY_PROTOCOLS_SEL && (TCFG_USER_BLE_ENABLE == 0)
#error "开启 le audio 功能需要使能 TCFG_USER_BLE_ENABLE"
#endif

#if (THIRD_PARTY_PROTOCOLS_SEL & FMNA_EN)
//存放token信息
#define CONFIG_FINDMY_INFO_ENABLE      		    1		//配置是否支持FINDMY存储
#else
#define CONFIG_FINDMY_INFO_ENABLE      		    0
#endif

#ifndef CONFIG_FINDMY_UARP_ENABLE
#define CONFIG_FINDMY_UARP_ENABLE               0
#endif

//*********************************************************************************//
//                                  le_audio 配置                                       //
//*********************************************************************************//

#define    LE_AUDIO_UNICAST_SOURCE_EN           (1 << 0)
#define    LE_AUDIO_UNICAST_SINK_EN             (1 << 1)
#define    LE_AUDIO_AURACAST_SOURCE_EN          (1 << 2)
#define    LE_AUDIO_AURACAST_SINK_EN            (1 << 3)
#define    LE_AUDIO_JL_CIS_CENTRAL_EN        (1 << 4)
#define    LE_AUDIO_JL_CIS_PERIPHERAL_EN          (1 << 5)
#define    LE_AUDIO_JL_BIS_TX_EN       (1 << 6)
#define    LE_AUDIO_JL_BIS_RX_EN         (1 << 7)

#ifndef TCFG_LE_AUDIO_APP_CONFIG
#define TCFG_LE_AUDIO_APP_CONFIG                (0)
#endif

#if TCFG_LE_AUDIO_APP_CONFIG && (TCFG_USER_BLE_ENABLE == 0)
#error "开启 le audio 功能需要使能 TCFG_USER_BLE_ENABLE"
#endif


#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SINK_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))

#if (THIRD_PARTY_PROTOCOLS_SEL & RCSP_MODE_EN)     // rcsp与le audio共用 BLE ACL 时，使用不同地址
#undef  TCFG_BT_BLE_BREDR_SAME_ADDR
#define  TCFG_BT_BLE_BREDR_SAME_ADDR 0x0
#endif

// #undef TCFG_LOWPOWER_LOWPOWER_SEL
// #define  TCFG_LOWPOWER_LOWPOWER_SEL 0x0//低功耗连接还有问题
#endif

#define LEA_TRANS_SIMPLEX       (1 << 0)
#define LEA_TRANS_DUPLEX        (1 << 1)

#define LEA_ROLE_UNFIX          (0 << 0)
#define LEA_ROLE_AS_TX          (1 << 0)
#define LEA_ROLE_AS_RX          (1 << 1)

#define LEA_ROLE_AS_CENTRAL     (1 << 0)
#define LEA_ROLE_AS_PERIPHERAL  (1 << 1)

#define LEA_CIG_1T1R_MODE       (1 << 0)
#define LEA_CIG_2T1R_MODE       (1 << 1)
#define LEA_CIG_1T2R_MODE       (1 << 2)

/* -----------------独立模式 PC/LINEIN/SPDIF 模块默认控制------- */
//没有独立模式的 需要在sdk_config.h定义对应的宏，有独立模式的，根据模式宏的值默认定义对应的宏
#if (TCFG_AS_WIRELESS_MIC_DSP_ENABLE && (TCFG_USB_SLAVE_AUDIO_SPK_ENABLE || TCFG_USB_SLAVE_AUDIO_MIC_ENABLE))
#define TCFG_PC_ENABLE       1
#endif

#ifndef TCFG_PC_ENABLE
#define TCFG_PC_ENABLE       TCFG_APP_PC_EN
#endif

#ifndef TCFG_AUDIO_LINEIN_ENABLE
#define TCFG_AUDIO_LINEIN_ENABLE   TCFG_APP_LINEIN_EN
#endif

#ifndef TCFG_SPDIF_ENABLE
#define TCFG_SPDIF_ENABLE    TCFG_APP_SPDIF_EN
#endif

#ifndef TCFG_AUDIO_FM_ENABLE
#define TCFG_AUDIO_FM_ENABLE     TCFG_APP_FM_EN
#endif

#ifndef TCFG_AUDIO_SPDIF_ENABLE
#define TCFG_AUDIO_SPDIF_ENABLE     TCFG_APP_SPDIF_EN
#endif

#ifndef TCFG_AUDIO_MIC_ENABLE
#define TCFG_AUDIO_MIC_ENABLE     TCFG_APP_MIC_EN
#endif

/* ------------------rule check------------------ */
#ifndef TCFG_APP_MUSIC_EN
#define TCFG_APP_MUSIC_EN  0
#endif


#ifndef TCFG_NOR_FS
#define TCFG_NOR_FS         0
#endif

#ifndef MBEDTLS_SELF_TEST
#define MBEDTLS_SELF_TEST   0
#endif

#ifndef TCFG_JSA1221_ENABLE
#define TCFG_JSA1221_ENABLE 0
#endif

#ifndef MBEDTLS_AES_SELF_TEST
#define MBEDTLS_AES_SELF_TEST   0
#endif

#ifndef MBEDTLS_AES_SELF_TEST
#define MBEDTLS_AES_SELF_TEST   0
#endif

#ifndef TCFG_USER_SOUNDBOX_ENABLE
#define TCFG_USER_SOUNDBOX_ENABLE  0
#endif

#ifndef TCFG_USER_SOUNDBOX_GLOBAL_ENABLE
#define TCFG_USER_SOUNDBOX_GLOBAL_ENABLE  0
#endif

#ifndef TCFG_BT_DONGLE_ENABLE
#define TCFG_BT_DONGLE_ENABLE   0
#endif

#ifndef TCFG_NOR_REC
#define TCFG_NOR_REC         0
#endif

#ifndef FLASH_INSIDE_REC_ENABLE
#define FLASH_INSIDE_REC_ENABLE     0
#endif

#ifndef TCFG_REC_FOLDER_NAME
#define TCFG_REC_FOLDER_NAME "JL_REC"
#endif
#ifndef TCFG_REC_FILE_NAME
#define TCFG_REC_FILE_NAME "aud_****"
#define TCFG_REC_FILE_NAME_PREFIX	"aud_"			//录音文件前缀名
#endif

#if !(THIRD_PARTY_PROTOCOLS_SEL & RCSP_MODE_EN)
#define	   RCSP_MODE			     RCSP_MODE_OFF
#endif

//单双备份的配置在board_xxx_global_cfg里配置，需要注意只有RCSP才支持单双备份，其余升级都是只支持双备份升级
//支持TWS同步升级，OTA_TWS_SAME_TIME_NEW宏需要配置为1，旧的流程已不再支持
#if (THIRD_PARTY_PROTOCOLS_SEL & RCSP_MODE_EN)
#define	   RCSP_MODE			     RCSP_MODE_SOUNDBOX
#include "rcsp_cfg.h"
#endif

// 详细功能参考rcsp_cfg.h
#if ((THIRD_PARTY_PROTOCOLS_SEL & (TME_EN | DMA_EN | GMA_EN | XIMALAYA_EN)))
#define    BT_MIC_EN                 1
#define    TCFG_ENC_SPEEX_ENABLE     0
#define    OTA_TWS_SAME_TIME_ENABLE  0     //是否支持TWS同步升级
#elif (THIRD_PARTY_PROTOCOLS_SEL & (LL_SYNC_EN | TUYA_DEMO_EN))
#define    OTA_TWS_SAME_TIME_ENABLE  (TCFG_USER_TWS_ENABLE)
#define    OTA_TWS_SAME_TIME_NEW     (TCFG_USER_TWS_ENABLE)     //使用新的tws ota流程
#define    TCFG_ENC_SPEEX_ENABLE     0
#else
#define    OTA_TWS_SAME_TIME_ENABLE  0
#define    OTA_TWS_SAME_TIME_NEW     0     //使用新的tws ota流程
#define    TCFG_ENC_SPEEX_ENABLE     0
#endif

#define CONFIG_MEDIA_LIB_USE_MALLOC    1
///USB 配置重定义
// #undef USB_DEVICE_CLASS_CONFIG
// #define USB_DEVICE_CLASS_CONFIG 									(AUDIO_CLASS)
/////要确保 上面 undef 后在include usb

#if TCFG_AS_WIRELESS_MIC_DSP_ENABLE
#define USB_PC_NO_APP_MODE                        1
#else
#define USB_PC_NO_APP_MODE                        0
#endif

#if TCFG_CHARGE_ENABLE
#define TCFG_USB_PORT_CHARGE                1
#endif

#include "btcontroller_mode.h"

#include "user_cfg_id.h"

#ifndef __LD__
#include "bt_profile_cfg.h"
#endif


#if TCFG_THIRD_PARTY_PROTOCOLS_ENABLE
#if(APP_ONLINE_DEBUG)
#error "they can not enable at the same time,just select one!!!"
#endif
#endif

#define TCFG_LOWPOWER_RAM_SIZE				0	                // 低功耗掉电ram大小，单位：128K，可设置值：0、2、3

//*********************************************************************************//
//                                 测试模式配置                                    //
//*********************************************************************************//
#if (CONFIG_BT_MODE == BT_NORMAL)
//enable dut mode,need disable sleep(TCFG_LOWPOWER_LOWPOWER_SEL = 0)
// #define TCFG_NORMAL_SET_DUT_MODE                  0
#if TCFG_NORMAL_SET_DUT_MODE
#undef  TCFG_LOWPOWER_LOWPOWER_SEL
#define TCFG_LOWPOWER_LOWPOWER_SEL                0
#endif

#else
#undef TCFG_BT_DUAL_CONN_ENABLE

#undef  TCFG_USER_TWS_ENABLE
#define TCFG_USER_TWS_ENABLE                      0     //tws功能使能

#undef TCFG_LOCAL_TWS_ENABLE
#define TCFG_LOCAL_TWS_ENABLE                          0

#undef  TCFG_USER_BLE_ENABLE
#define TCFG_USER_BLE_ENABLE                      1     //BLE功能使能

#undef TCFG_BT_BLE_BREDR_SAME_ADDR
#define  TCFG_BT_BLE_BREDR_SAME_ADDR     0

#undef  TCFG_AUTO_SHUT_DOWN_TIME
#define TCFG_AUTO_SHUT_DOWN_TIME		          0

#undef  TCFG_SYS_LVD_EN
#define TCFG_SYS_LVD_EN						      0

#undef  TCFG_LOWPOWER_LOWPOWER_SEL
#define TCFG_LOWPOWER_LOWPOWER_SEL                0

// #undef TCFG_AUDIO_DAC_LDO_VOLT
// #define TCFG_AUDIO_DAC_LDO_VOLT			   DUT_AUDIO_DAC_LDO_VOLT

#undef TCFG_LOWPOWER_POWER_SEL
#define TCFG_LOWPOWER_POWER_SEL				PWR_LDO15

#undef  TCFG_PWMLED_ENABLE
#define TCFG_PWMLED_ENABLE					DISABLE_THIS_MOUDLE

#undef  TCFG_ADKEY_ENABLE
#define TCFG_ADKEY_ENABLE                   DISABLE_THIS_MOUDLE

#undef  TCFG_IOKEY_ENABLE
#define TCFG_IOKEY_ENABLE					DISABLE_THIS_MOUDLE

#undef TCFG_TEST_BOX_ENABLE
#define TCFG_TEST_BOX_ENABLE			    0

#undef TCFG_AUTO_POWERON_ENABLE
#define TCFG_AUTO_POWERON_ENABLE    1

#undef TCFG_CFG_TOOL_ENABLE
#define TCFG_CFG_TOOL_ENABLE 0
#undef TCFG_USB_HOST_ENABLE
#define TCFG_USB_HOST_ENABLE 0 //U盘使能
/* #undef TCFG_UART0_ENABLE
#define TCFG_UART0_ENABLE					DISABLE_THIS_MOUDLE */

#endif //(CONFIG_BT_MODE != BT_NORMAL)


#if TCFG_USER_TWS_ENABLE

#define CONFIG_TWS_COMMON_ADDR_AUTO             0       /* 自动生成TWS配对后的MAC地址 */
#define CONFIG_TWS_COMMON_ADDR_USED_LEFT        1       /* 使用左耳的MAC地址作为TWS配对后的地址
                                                           可配合烧写器MAC地址自增功能一起使用
                                                           多台交叉配对会出现MAC地址相同情况 */
#define CONFIG_TWS_COMMON_ADDR_SELECT           CONFIG_TWS_COMMON_ADDR_AUTO

//*********************************************************************************//
//                                 对耳配置方式配置                                    //
//*********************************************************************************//
#define CONFIG_TWS_CONNECT_SIBLING_TIMEOUT    4    /* 开机或超时断开后对耳互连超时时间，单位s */
// #define CONFIG_TWS_REMOVE_PAIR_ENABLE              [> 不连手机的情况下双击按键删除配对信息 <]
//#define CONFIG_TWS_POWEROFF_SAME_TIME         1    /*按键关机时两个耳机同时关机*/

#define ONE_KEY_CTL_DIFF_FUNC                 1    /*通过左右耳实现一个按键控制两个功能*/
#define CONFIG_TWS_SCO_ONLY_MASTER			  0	   /*通话的时候只有主机出声音*/

/* 配对方式选择 */
#define CONFIG_TWS_PAIR_BY_CLICK            0      /* 按键发起配对 */
#define CONFIG_TWS_PAIR_BY_AUTO             1      /* 开机自动配对 */
#define CONFIG_TWS_PAIR_BY_BOX              2      /* 测试盒/充电仓配对 */
#define CONFIG_TWS_PAIR_MODE                TCFG_BT_TWS_PAIR_MODE


/* 声道确定方式选择 */
#define CONFIG_TWS_MASTER_AS_LEFT               0 //主机作为左耳
#define CONFIG_TWS_MASTER_AS_RIGHT              1 //主机作为右耳
#define CONFIG_TWS_AS_LEFT                      2 //固定左耳
#define CONFIG_TWS_AS_RIGHT                     3 //固定右耳
#define CONFIG_TWS_START_PAIR_AS_LEFT           4 //双击发起配对的耳机做左耳
#define CONFIG_TWS_START_PAIR_AS_RIGHT          5 //双击发起配对的耳机做右耳
#define CONFIG_TWS_EXTERN_UP_AS_LEFT            6 //外部有上拉电阻作为左耳
#define CONFIG_TWS_EXTERN_DOWN_AS_LEFT          7 //外部有下拉电阻作为左耳
#define CONFIG_TWS_EXTERN_UP_AS_RIGHT           8 //外部有上拉电阻作为右耳
#define CONFIG_TWS_EXTERN_DOWN_AS_RIGHT         9 //外部有下拉电阻作为右耳
#define CONFIG_TWS_CHANNEL_SELECT_BY_BOX        10 //充电仓/测试盒决定左右耳
#define CONFIG_TWS_CHANNEL_SELECT             TCFG_BT_TWS_CHANNEL_SELECT //配对方式选择

#define CONFIG_TWS_CHANNEL_CHECK_IO           IO_PORTA_07					//上下拉电阻检测引脚


#if CONFIG_TWS_PAIR_MODE != CONFIG_TWS_PAIR_BY_CLICK
#if (CONFIG_TWS_CHANNEL_SELECT == CONFIG_TWS_START_PAIR_AS_LEFT) ||\
    (CONFIG_TWS_CHANNEL_SELECT == CONFIG_TWS_START_PAIR_AS_RIGHT)
#undef CONFIG_TWS_CHANNEL_SELECT
#define CONFIG_TWS_CHANNEL_SELECT             CONFIG_TWS_MASTER_AS_LEFT
#endif
#endif

#if CONFIG_TWS_USE_COMMMON_ADDR == 0
#undef TCFG_TWS_AUTO_ROLE_SWITCH_ENABLE
#define TCFG_TWS_AUTO_ROLE_SWITCH_ENABLE 0
#endif

#if TCFG_CHARGESTORE_ENABLE
#undef CONFIG_TWS_CHANNEL_SELECT
#define CONFIG_TWS_CHANNEL_SELECT             CONFIG_TWS_CHANNEL_SELECT_BY_BOX //充电仓区分左右
#endif


#if TCFG_TEST_BOX_ENABLE && (!TCFG_CHARGESTORE_ENABLE)
#define CONFIG_TWS_SECECT_CHARGESTORE_PRIO    1 //测试盒配置左右耳优先
#else
#define CONFIG_TWS_SECECT_CHARGESTORE_PRIO    0
#endif //TCFG_TEST_BOX_ENABLE

#define TCFG_TWS_INIT_AFTER_POWERON_TONE_PLAY_END 1     //tws播完开机提示音再初始化，处理提示音不同步问题

#define CONFIG_A2DP_GAME_MODE_ENABLE            0  //游戏模式
#define CONFIG_A2DP_GAME_MODE_DELAY_TIME        35  //游戏模式延时ms

//*********************************************************************************//
//      低延时游戏模式脚步声、枪声增强,需使能蓝牙音乐10段eq以及蓝牙音乐drc
//      用户开关宏AUDIO_GAME_EFFECT_CONFIG(开关蓝牙低延时模式的游戏音效)
//      低延时eq效果文件使用eq_game_eff.bin,调试时需保存成该文件,并在批处理-res后添加
//      非低延时eq效果文件使用eq_cfg_hw.bin,也需在批处理-res后添加
//*********************************************************************************//
#if CONFIG_A2DP_GAME_MODE_ENABLE
#define AUDIO_GAME_EFFECT_CONFIG  1  //低延时游戏模式脚步声、枪声增强 1:使能、0：关闭
#else
#define AUDIO_GAME_EFFECT_CONFIG  0  //低延时游戏模式脚步声、枪声增强 1:使能、0：关闭
#endif


//*********************************************************************************//
//                                 对耳电量显示方式                                //
//*********************************************************************************//

#if TCFG_BT_DISPLAY_BAT_ENABLE
#define CONFIG_DISPLAY_TWS_BAT_LOWER          1 //对耳手机端电量显示，显示低电量耳机的电量
#define CONFIG_DISPLAY_TWS_BAT_HIGHER         2 //对耳手机端电量显示，显示高电量耳机的电量
#define CONFIG_DISPLAY_TWS_BAT_LEFT           3 //对耳手机端电量显示，显示左耳的电量
#define CONFIG_DISPLAY_TWS_BAT_RIGHT          4 //对耳手机端电量显示，显示右耳的电量

#define CONFIG_DISPLAY_TWS_BAT_TYPE           CONFIG_DISPLAY_TWS_BAT_LOWER
#endif

#define CONFIG_DISPLAY_DETAIL_BAT             0 //BLE广播显示具体的电量
#define CONFIG_NO_DISPLAY_BUTTON_ICON         1 //BLE广播不显示按键界面,智能充电仓置1

#endif //TCFG_USER_TWS_ENABLE



//*********************************************************************************//
//                                 电源切换配置                                    //
//*********************************************************************************//

#define PHONE_CALL_USE_LDO15	CONFIG_PHONE_CALL_USE_LDO15

//*********************************************************************************//
//                                 时钟切换配置                                    //
//*********************************************************************************//
#define BT_NORMAL_HZ	            24000000

//*********************************************************************************//
//                                 rtc时钟源配置                                   //
//*********************************************************************************//
#define RTC_CLK_RES_SEL	            CLK_SEL_32K


//*********************************************************************************//
//                                  低功耗配置                                     //
//*********************************************************************************//
#if TCFG_IRKEY_ENABLE
#undef  TCFG_LOWPOWER_LOWPOWER_SEL
#define TCFG_LOWPOWER_LOWPOWER_SEL			0                     //开红外不进入低功耗
#endif  /* #if TCFG_IRKEY_ENABLE */

//*********************************************************************************//
//                            LED使用 16SLOT TIMER 同步                            //
//*********************************************************************************//
//LED模块使用slot timer同步使用注意点:
//	1.soundbox不开该功能, 原因: 默认打开osc时钟, 使用原来的osc流程同步即可
//	2.带sd卡earphone不开该功能, 一般为单耳, 不需要同步, 使用原来的流程(lrc)
//	3.一般用在tws应用中, 而且默认关闭osc;
#if TCFG_USER_TWS_ENABLE
#define TCFG_PWMLED_USE_SLOT_TIME			ENABLE_THIS_MOUDLE
#endif

//*********************************************************************************//
//                                 升级配置                                        //
//*********************************************************************************//
//升级LED显示使能
#define UPDATE_LED_REMIND
//升级提示音使能
#define UPDATE_VOICE_REMIND


// #undef CONFIG_UPDATE_JUMP_TO_MASK
// #ifndef CONFIG_UPDATE_JUMP_TO_MASK
// #define CONFIG_UPDATE_JUMP_TO_MASK              0   	//配置升级到loader的方式0为直接reset,1为跳转(适用于芯片电源由IO口KEEP住的方案,需要注意检查跳转前是否将使用DMA的硬件模块全部关闭)
// #endif

// //用户串口主从机升级
// #define USER_UART_UPDATE_ENABLE           0//用于客户开发上位机或者多MCU串口升级方案
// #define UART_UPDATE_SLAVE	0
// #define UART_UPDATE_MASTER	1
// //配置串口升级的角色
// #define UART_UPDATE_ROLE	UART_UPDATE_SLAVE

#define TCFG_UPDATE_UART_DEV 0x1 //普通IO串口升级选择串口号
#define CONFIG_UPDATE_MUTIL_CPU_UART_DEV  0x2 //多mcu串口交互升级选择串口号

#if CONFIG_UPDATE_MUTIL_CPU_UART
#if TCFG_UPDATE_UART_ROLE
#error "they can not enable at the same time,just select one!!!"
#endif
#endif

#if TCFG_UPDATE_UART_IO_EN
#undef TCFG_CHARGESTORE_ENABLE
#undef TCFG_TEST_BOX_ENABLE
#define TCFG_CHARGESTORE_ENABLE				DISABLE_THIS_MOUDLE       //用户串口升级也使用了UART1
#endif

//设备升级
#if TCFG_APP_MUSIC_EN
#define CONFIG_SD_UPDATE_ENABLE
#define CONFIG_USB_UPDATE_ENABLE
#define TCFG_DEV_UPDATE_IF_NOFILE_ENABLE   0//0：设备上线直接查找升级文件 1：无音乐文件时才查找升级文件
#endif
//*********************************************************************************//
//                                 Audio配置                                        //
//*********************************************************************************//

/*
 *Hi-Res Audio:Aux/USB Audio
 *Hi-Res Wireless Audio::LDAC/LHDC
 */
#if (TCFG_BT_SUPPORT_LHDC_V5 ||TCFG_BT_SUPPORT_LHDC || TCFG_BT_SUPPORT_LDAC)
#define TCFG_HI_RES_AUDIO_ENEBALE
#endif

#ifndef TCFG_AUDIO_MIC_PWR_PORT
#define TCFG_AUDIO_MIC_PWR_PORT NO_CONFIG_PORT
#endif

#ifndef TCFG_AUDIO_MIC1_PWR_PORT
#define TCFG_AUDIO_MIC1_PWR_PORT NO_CONFIG_PORT
#endif

#ifndef TCFG_AUDIO_MIC2_PWR_PORT
#define TCFG_AUDIO_MIC2_PWR_PORT NO_CONFIG_PORT
#endif

#ifndef TCFG_AUDIO_PLNK_SCLK_PIN
#define TCFG_AUDIO_PLNK_SCLK_PIN NO_CONFIG_PORT
#endif

#ifndef TCFG_AUDIO_PLNK_DAT0_PIN
#define TCFG_AUDIO_PLNK_DAT0_PIN NO_CONFIG_PORT
#endif

#ifndef TCFG_AUDIO_PLNK_DAT1_PIN
#define TCFG_AUDIO_PLNK_DAT1_PIN NO_CONFIG_PORT
#endif

#define  SYS_VOL_TYPE 	VOL_TYPE_DIGITAL/*目前仅支持软件数字音量模式*/

#if TCFG_AUDIO_CVP_SMS_ANS_MODE			/*单MIC+ANS通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_ANS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_NORMAL
#elif (TCFG_AUDIO_CVP_SMS_DNS_MODE) /*单MIC+DNS通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_DNS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_NORMAL
#elif (TCFG_AUDIO_CVP_DMS_ANS_MODE) /*双MIC+ANS通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		ENABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_ANS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_NORMAL
#elif (TCFG_AUDIO_CVP_DMS_DNS_MODE) /*双MIC+DNS通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		ENABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_DNS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_NORMAL
#elif (TCFG_AUDIO_CVP_DMS_FLEXIBLE_ANS_MODE) /*话务双MIC+ANS通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		ENABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_ANS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_FLEXIBLE
#elif (TCFG_AUDIO_CVP_DMS_FLEXIBLE_DNS_MODE) /*话务双MIC+DNS通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		ENABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_DNS_MODE
#define TCFG_AUDIO_DMS_SEL	  	        DMS_FLEXIBLE
#elif (TCFG_AUDIO_CVP_3MIC_MODE) /*3MIC通话*/
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    ENABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_DNS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_NORMAL
#else
#define TCFG_AUDIO_TRIPLE_MIC_ENABLE    DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_DUAL_MIC_ENABLE		DISABLE_THIS_MOUDLE
#define TCFG_AUDIO_CVP_NS_MODE	  	    CVP_ANS_MODE
#define TCFG_AUDIO_DMS_SEL	  	    	DMS_NORMAL
#endif/*TCFG_AUDIO_CVP_DMS_DNS_MODE*/

#if TCFG_ESCO_DL_CVSD_SR_USE_16K
#define TCFG_AUDIO_CVP_BAND_WIDTH_CFG   (CVP_WB_EN) //只保留16k参数
#else
#define TCFG_AUDIO_CVP_BAND_WIDTH_CFG   (CVP_NB_EN | CVP_WB_EN)  //同时保留8k和16k的参数
#endif

/*使能iis输出外部参考数据*/
#if (TCFG_IIS_NODE_ENABLE == 1) && (TCFG_DAC_NODE_ENABLE == 0)
#define TCFG_AUDIO_CVP_OUTPUT_WAY_IIS_ENABLE    1
#else
#define TCFG_AUDIO_CVP_OUTPUT_WAY_IIS_ENABLE    0
#endif

/*Audio数据导出配置:通过蓝牙spp导出/sd写卡导出/uart写卡导出*/
#define AUDIO_DATA_EXPORT_VIA_UART	1
#define AUDIO_DATA_EXPORT_VIA_SPP 	2
#define AUDIO_DATA_EXPORT_VIA_SD	3
#define TCFG_AUDIO_DATA_EXPORT_DEFINE		DISABLE_THIS_MOUDLE

#if TCFG_DATA_EXPORT_NODE_ENABLE
#undef TCFG_AUDIO_DATA_EXPORT_DEFINE
#define TCFG_AUDIO_DATA_EXPORT_DEFINE		AUDIO_DATA_EXPORT_VIA_UART
#endif

/*
 *蓝牙spp数据导出的mic 通道，调试双麦ENC时,需要和ENC的mic通道保持一致
 *目前支持导出2路mic数据
 */
#if TCFG_AUDIO_TRIPLE_MIC_ENABLE
#define TCFG_SPP_DATA_EXPORT_ADC_MIC_CHA	(AUDIO_ADC_MIC_0 | AUDIO_ADC_MIC_1 | AUDIO_ADC_MIC_2)
#else
#define TCFG_SPP_DATA_EXPORT_ADC_MIC_CHA	(AUDIO_ADC_MIC_0 | AUDIO_ADC_MIC_1)
#endif

#if TCFG_AUDIO_CVP_DEVELOP_ENABLE			/*通话第三方算法*/
#define TCFG_CVP_DEVELOP_ENABLE 		CVP_CFG_USER_DEFINED
#endif/*TCFG_AUDIO_CVP_DEVELOP_ENABLE*/

#if (TCFG_CVP_DEVELOP_ENABLE == CVP_CFG_AIS_3MIC)
#define CONFIG_BOARD_AISPEECH_NR
#endif /*TCFG_CVP_DEVELOP_ENABLE*/

/*Audio Smart Voice*/
#ifndef TCFG_SMART_VOICE_ENABLE
#define TCFG_SMART_VOICE_ENABLE 		    DISABLE_THIS_MOUDLE
#endif
#ifndef TCFG_AUDIO_KWS_LANGUAGE_SEL
#define TCFG_AUDIO_KWS_LANGUAGE_SEL    KWS_CH//近场中文
#endif

#define TCFG_KWS_VOICE_EVENT_HANDLE_ENABLE 	TCFG_SMART_VOICE_ENABLE //语音事件处理流程开关
#if TCFG_SMART_VOICE_ENABLE
#define TCFG_VAD_LOWPOWER_CLOCK             VAD_CLOCK_USE_PMU_STD12M
#else
#define TCFG_VAD_LOWPOWER_CLOCK             VAD_CLOCK_USE_LRC
#endif/*TCFG_AUDIO_SMART_VOICE_ENABLE*/
#if TCFG_KWS_VOICE_RECOGNITION_ENABLE
#define TCFG_CALL_KWS_SWITCH_ENABLE         DISABLE_THIS_MOUDLE
#else
#define TCFG_CALL_KWS_SWITCH_ENABLE         TCFG_SMART_VOICE_ENABLE
#endif /*TCFG_KWS_VOICE_RECOGNITION_ENABLE*/

/*
 *第三方ASR（语音识别）配置
 *(1)用户自己开发算法
 *#define TCFG_AUDIO_ASR_DEVELOP             ASR_CFG_USER_DEFINED
 *(2)使用思必驰ASR算法
 *#define TCFG_AUDIO_ASR_DEVELOP             ASR_CFG_AIS
 */
#define ASR_CFG_USER_DEFINED	1
#define ASR_CFG_AIS				2
#define TCFG_AUDIO_ASR_DEVELOP				DISABLE_THIS_MOUDLE

#if (TCFG_AUDIO_ASR_DEVELOP	== ASR_CFG_AIS)
#undef TCFG_SMART_VOICE_ENABLE
#undef TCFG_KWS_VOICE_EVENT_HANDLE_ENABLE
#undef TCFG_VAD_LOWPOWER_CLOCK
#define TCFG_SMART_VOICE_ENABLE 		    DISABLE_THIS_MOUDLE
#define TCFG_KWS_VOICE_EVENT_HANDLE_ENABLE 	TCFG_SMART_VOICE_ENABLE //语音事件处理流程开关
#define TCFG_VAD_LOWPOWER_CLOCK             VAD_CLOCK_USE_RC_AND_BTOSC
#define CONFIG_BOARD_AISPEECH_VAD_ASR   1
#endif /*TCFG_AUDIO_ASR_DEVELOP*/

/*
 *蓝牙音频能量检测使能配置
 *(1)1t2抢断播放需要使能能量检测
 *(2)蓝牙后台需要使能能量检测
 */
#if (((TCFG_A2DP_PREEMPTED_ENABLE == 1) || (TCFG_BT_BACKGROUND_ENABLE == 1)))
#ifndef CONFIG_CPU_BR29
#define TCFG_A2DP_SBC_SILENCE_DETECT_ENABLE	1
#define TCFG_A2DP_AAC_SILENCE_DETECT_ENABLE TCFG_BT_SUPPORT_AAC
#define TCFG_A2DP_LDAC_SILENCE_DETECT_ENABLE TCFG_BT_SUPPORT_LDAC
#else
#define TCFG_A2DP_SBC_SILENCE_DETECT_ENABLE	0
#define TCFG_A2DP_AAC_SILENCE_DETECT_ENABLE	0
#define TCFG_A2DP_LDAC_SILENCE_DETECT_ENABLE 0
#endif
#else
#define TCFG_A2DP_SILENCE_DETECT_ENABLE	0
#define TCFG_A2DP_SBC_SILENCE_DETECT_ENABLE	0
#define TCFG_A2DP_AAC_SILENCE_DETECT_ENABLE	0
#define TCFG_A2DP_LDAC_SILENCE_DETECT_ENABLE 0
#endif

/*
 * <<蓝牙音频播放使能控制>>
 * 比如关闭A2DP播放器，则手机播歌的时候，蓝牙数据传输是正常的，但是因为没有使能解码器，
 * 所以没有声音
 */
#define TCFG_BT_A2DP_PLAYER_ENABLE		1
#define TCFG_BT_ESCO_PLAYER_ENABLE		1

#if (TCFG_SMART_VOICE_ENABLE && TCFG_SMART_VOICE_USE_AEC)
#if (TCFG_AUDIO_GLOBAL_SAMPLE_RATE == 0) || (TCFG_AUDIO_GLOBAL_SAMPLE_RATE % 16000)
#error "TCFG_AUDIO_GLOBAL_SAMPLE_RATE 需要设置16000的倍数"
#endif /*TCFG_AUDIO_GLOBAL_SAMPLE_RATE*/
#endif /*TCFG_SMART_VOICE_ENABLE*/

#if (TCFG_AUDIO_CVP_SMS_ANS_MODE + TCFG_AUDIO_CVP_SMS_DNS_MODE \
   + TCFG_AUDIO_CVP_DMS_ANS_MODE + TCFG_AUDIO_CVP_DMS_DNS_MODE \
   + TCFG_AUDIO_CVP_DMS_FLEXIBLE_ANS_MODE + TCFG_AUDIO_CVP_DMS_FLEXIBLE_DNS_MODE \
   + TCFG_AUDIO_CVP_3MIC_MODE \
   + TCFG_AUDIO_CVP_DMS_HYBRID_DNS_MODE + TCFG_AUDIO_CVP_DMS_AWN_DNS_MODE \
   ) > 1
#error "整个SDK数据流里面只能使用一种模式的CVP通话节点"
#endif

//*********************************************************************************//
//                    充电中按键清除手机配对信息配置                               //
//*********************************************************************************//

#define CHARGING_CLEAN_PHONE_INFO       0



//*********************************************************************************//
//                                 调音工具                                        //
//*********************************************************************************//
#define TCFG_ONLINE_ENABLE                  TCFG_CFG_TOOL_ENABLE    //是否支持音效在线调试功能
#define TCFG_NULL_COMM						0				//不支持通信
#define TCFG_UART_COMM						1				//串口通信
#define TCFG_SPP_COMM						2				//SPP通信
#define TCFG_USB_COMM						3				//USB通信

/***********************************非用户配置区***********************************/





#include "usb_std_class_def.h"
#if TCFG_CFG_TOOL_ENABLE
#if (TCFG_COMM_TYPE == TCFG_USB_COMM)
#undef TCFG_USB_CDC_BACKGROUND_RUN
#define TCFG_USB_CDC_BACKGROUND_RUN         ENABLE
#endif
#if (TCFG_COMM_TYPE == TCFG_UART_COMM)
#undef TCFG_USB_CDC_BACKGROUND_RUN
#define TCFG_USB_CDC_BACKGROUND_RUN         DISABLE
#endif
#endif
#include "usb_common_def.h"

/*spp数据导出配置*/
#if ((TCFG_AUDIO_DATA_EXPORT_DEFINE == AUDIO_DATA_EXPORT_VIA_SPP) || TCFG_AUDIO_MIC_DUT_ENABLE)
#undef TCFG_USER_TWS_ENABLE
#undef TCFG_USER_BLE_ENABLE
#undef TCFG_BD_NUM
#undef TCFG_BT_SUPPORT_SPP
#undef TCFG_BT_SUPPORT_A2DP
#define TCFG_USER_TWS_ENABLE        0//spp数据导出，关闭tws
#define TCFG_USER_BLE_ENABLE        0//spp数据导出，关闭ble
#define TCFG_BD_NUM					1//连接设备个数配置
#define TCFG_BT_SUPPORT_SPP	1
#define TCFG_BT_SUPPORT_A2DP   0
#define APP_ONLINE_DEBUG            1//通过spp导出数据
#else
#define APP_ONLINE_DEBUG            0//在线APP调试,发布默认不开
#endif/*TCFG_AUDIO_DATA_EXPORT_DEFINE*/

//*********************************************************************************//
//                    需要spp调试的配置                                            //
//*********************************************************************************//
#if ( \
        TCFG_AEC_TOOL_ONLINE_ENABLE                                     || \
        TCFG_AUDIO_DUT_ENABLE   	                                    || \
        TCFG_ANC_TOOL_DEBUG_ONLINE                                      || \
        TCFG_LP_TOUCH_KEY_BT_TOOL_ENABLE                                || \
        (TCFG_CFG_TOOL_ENABLE && (TCFG_COMM_TYPE == TCFG_SPP_COMM))     || \
        TCFG_SPEAKER_EQ_NODE_ENABLE                                     \
    )
#undef TCFG_BT_SUPPORT_SPP
#undef APP_ONLINE_DEBUG
#define TCFG_BT_SUPPORT_SPP	1
#define APP_ONLINE_DEBUG            1
#endif

#if APP_ONLINE_DEBUG
#undef THIRD_PARTY_PROTOCOLS_SEL
#if (TCFG_THIRD_PARTY_PROTOCOLS_ENABLE && (TCFG_THIRD_PARTY_PROTOCOLS_SEL & (RCSP_MODE_EN | GFPS_EN | MMA_EN | FMNA_EN | REALME_EN | SWIFT_PAIR_EN | DMA_EN | CUSTOM_DEMO_EN | XIMALAYA_EN))) || ((TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SINK_EN | LE_AUDIO_JL_UNICAST_SINK_EN)))
#define THIRD_PARTY_PROTOCOLS_SEL  (TCFG_THIRD_PARTY_PROTOCOLS_SEL | ONLINE_DEBUG_EN)
#else
#define THIRD_PARTY_PROTOCOLS_SEL  (ONLINE_DEBUG_EN)
#endif
#endif

#if TCFG_CFG_TOOL_ENABLE
#undef EQ_SECTION_MAX
#define EQ_SECTION_MAX (32+2)//2多阶高低通滤波器
#endif

#ifndef EQ_SECTION_MAX
#if TCFG_EQ_ENABLE
#define EQ_SECTION_MAX (32+2)//2多阶高低通滤波器
#endif
#endif

#define MULTI_OUTPUT_DEV_EN       0//多设备输出使能，用于控制一些特殊的场景，例如iis_tx与le_audio_source延时对等

#define MEDIA_UNIFICATION_EN   1 //音乐播放器统一使用一个流程框图(媒体)

#define TCFG_USER_RSSI_TEST_EN   0   //通过spp获取耳机RSSI值，需要使能USER_SUPPORT_PROFILE_SPP


#ifdef CONFIG_CODE_MOVABLE_ENABLE
///支持代码动态加载到ram

//FM 一部分代码动态加载到ram
#define TCFG_CODE_RUN_RAM_FM_CODE            1

#ifdef CONFIG_CPU_BR28
//BT 一部分代码加载到ram
#define TCFG_CODE_RUN_RAM_BT_CODE            1
//AAC 一部分代码加载到ram
#define TCFG_CODE_RUN_RAM_AAC_CODE           1
#else
//BT 一部分代码加载到ram
#define TCFG_CODE_RUN_RAM_BT_CODE            0
//AAC 一部分代码加载到ram
#define TCFG_CODE_RUN_RAM_AAC_CODE           0
#endif


#ifdef CONFIG_CPU_BR56
//AEC 一部分代码加载到ram
#define TCFG_CODE_RUN_RAM_AEC_CODE           0
#else
#define TCFG_CODE_RUN_RAM_AEC_CODE           1
#endif

#ifdef CONFIG_CPU_BR27
#define TCFG_CODE_RUN_RAM_MIC_EFF_CODE       0
#else
#define TCFG_CODE_RUN_RAM_MIC_EFF_CODE       1
#endif

#else
///不支持代码动态加载到ram
#define TCFG_CODE_RUN_RAM_FM_CODE            0
#define TCFG_CODE_RUN_RAM_BT_CODE            0
#define TCFG_CODE_RUN_RAM_AAC_CODE           0
#define TCFG_CODE_RUN_RAM_AEC_CODE           0
#define TCFG_CODE_RUN_RAM_MIC_EFF_CODE       0
#endif

#ifndef TCFG_LP_TOUCH_KEY_ENABLE
#define TCFG_LP_TOUCH_KEY_ENABLE 	0
#endif

#define  TCFG_BLE_BRIDGE_EDR_ENALBE 0x0   //ios 一键连接，ctkd
#if TCFG_BLE_BRIDGE_EDR_ENALBE   //一键连接必须同地址
#undef  TCFG_BT_BLE_BREDR_SAME_ADDR
#define  TCFG_BT_BLE_BREDR_SAME_ADDR 0x1
#endif

#define TCFG_BT_SUPPORT_BIP         0X0
#if TCFG_BT_SUPPORT_BIP
#undef TCFG_BT_MUSIC_INFO_ENABLE
#define TCFG_BT_MUSIC_INFO_ENABLE 1 // 歌曲信息显示
#endif

//检查IAP与MSD
#if TCFG_USB_APPLE_DOCK_EN && TCFG_USB_SLAVE_MSD_ENABLE
#error "IAP 与 MSD 只能开启其中一个"
#endif

#define TCFG_VIRTUAL_SURROUND_EFF_MODULE_NODE_ENABLE (TCFG_VIRTUAL_SURROUND_PRO_MODULE_NODE_ENABLE || TCFG_VIRTUAL_SURROUND_2T4_MODULE_NODE_ENABLE || TCFG_VIRTUAL_SURROUND_2T5_MODULE_NODE_ENABLE)

//cache配置放到可视化工具板级配置来配
#ifndef TCFG_FREE_ICACHE0_WAY_NUM
#define TCFG_FREE_ICACHE0_WAY_NUM              0
#endif
#ifndef TCFG_FREE_ICACHE1_WAY_NUM
#define TCFG_FREE_ICACHE1_WAY_NUM              0
#endif
#ifndef TCFG_FREE_DCACHE_WAY_NUM
#define TCFG_FREE_DCACHE_WAY_NUM               0
#endif

#endif
