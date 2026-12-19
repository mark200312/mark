#ifdef SUPPORT_MS_EXTENSIONS  // 仅当编译器支持 MS 扩展(段前缀 pragma)时才做代码/数据段划分，否则按默认段摆放
#pragma bss_seg(".app_main.data.bss")  // 把本模块的未初始化全局变量归到独立 bss 段，便于查看/裁剪各模块内存占用
#pragma data_seg(".app_main.data")  // 把本模块已初始化的全局变量归到独立 data 段
#pragma const_seg(".app_main.text.const")  // 把本模块的常量表归到独立 const 段，避免与代码、其它模块的常量混放
#pragma code_seg(".app_main.text")  // 把本模块代码归到独立 text 段，方便按模块定位、裁剪 flash 占用
#endif  // SUPPORT_MS_EXTENSIONS 段划分配置结束
#include "system/includes.h"  // 系统总头文件：内核任务调度、消息队列、系统时钟、内存管理等基础接口
#include "app_config.h"  // 应用配置总头文件，集中定义各功能模块的开关宏
#include "gpadc.h"  // GPADC 驱动，用于电池电压、AD 按键等模拟量采样
#include "app_tone.h"  // 提示音接口：开关机音、按键音、低电提示音等
#include "gpio_config.h"  // 板级 GPIO 配置，声明各引脚功能与上下拉/驱动能力
#include "app_main.h"  // 本模块对外接口：app_var、模式切换、消息分发等
#include "asm/charge.h"  // 芯片底层充电模块接口：充电状态、LDO5V 检测、充电唤醒等
#include "update.h"  // 固件升级(OTA/USB/UART)相关接口
#include "app_power_manage.h"  // 电源管理接口：软关机、低电检测、唤醒源管理等
#include "audio_config.h"  // 音频通路配置接口：DAC/ADC、音量、音效节点参数
#include "app_charge.h"  // 应用层充电管理接口：充电事件标志、充满标志、仓内外检测
#include "bt_profile_cfg.h"  // 蓝牙 profile 配置，用于裁剪 HFP/A2DP/SPP 等协议功能
#include "update_loader_download.h"  // 升级 loader 下载接口，用于 bootloader 阶段的双备份升级
#include "idle.h"  // IDLE(空闲/充电/待机)模式接口，声明 idle 模式进入函数及子状态
#include "bt_tws.h"  // TWS 互联接口：对耳连接、主从角色、按键消息同步
#include "key_driver.h"  // 按键驱动接口：按键初始化、按键消息、按键唤醒
#include "user_cfg.h"  // 用户配置接口，负责读取/保存音量、模式等用户参数
#include "app_default_msg_handler.h"  // 默认消息处理接口，用于注册消息拦截回调
#include "app_music.h"  // 音乐播放模式接口
#include "fm.h"  // FM 收音模式接口
#include "pc.h"  // PC(U盘/USB 声卡)模式接口
#include "linein.h"  // LINEIN 模拟音频输入模式接口
#include "linein_dev.h"  // LINEIN 输入设备驱动接口
#include "soundbox.h"  // 音箱公共接口，集中引用各模式与应用层公共声明
#include "rtc.h"  // 实时时钟/闹钟接口
#include "record.h"  // 录音模式接口
#include "usb/usb_task.h"  // USB 任务接口：USB 插入检测、USB 音频/U 盘任务调度
#include "usb/device/usb_stack.h"  // USB 设备协议栈接口，用于判断 USB 枚举/配置状态
#include "ui/ui_api.h"  // UI 显示接口，负责 LED/LCD/数码管等界面绘制
#include "ui_manage.h"  // UI 管理接口，负责界面切换与刷新调度
#include "alarm.h"  // 闹钟功能接口
#include "spdif.h"  // SPDIF 数字音频输入模式接口
#include "power_on.h"  // 开机流程接口：开机电压检测、开机原因判断
#include "key/adkey.h"  // AD 按键驱动，提供 AD 按键按下状态查询
#include "key/iokey.h"  // IO 按键驱动，提供 IO 按键按下状态查询
#include "trim.h"  // 芯片 trim(出厂校准值)读取接口
#include "iis.h"  // IIS(I2S)数字音频接口模式
#include "mic.h"  // MIC(麦克风/扩音)模式接口
#include "dsp_mode.h"  // DSP 模式接口(纯音效处理，不走蓝牙)
#include "loudspeaker.h"  // 扩音器模式接口
#include "dev_manager.h"  // 设备管理接口：设备上线/下线、设备列表管理
#include "app_mode_update.h"  // 升级模式接口，声明升级模式进入函数
#include "sdfile.h"  // SD/TF 卡文件系统接口
#include "mix_record_api.h"  // 混合录音(混音录制)接口
#include "app_version.h"  // 版本号信息，配合版本段打印使用
#include "app_mode_sink.h"  // SINK 模式(本地 TWS 从机)接口
#include "le_broadcast.h"  // BLE Audio 广播底层接口
#include "app_le_broadcast.h"  // BLE Audio 广播应用层接口：收发角色、组网
#include "rcsp_device_status.h"  // RCSP(手机 APP 互联)设备状态上报接口
#if LEA_DUAL_STREAM_MERGE_TRANS_MODE  // 仅在 LE Audio 双流合并传输(环绕声)方案下才需要该头文件
#include "surround_sound.h"  // 环绕声接口：角色设置与环绕声模式进入
#endif  // LEA_DUAL_STREAM_MERGE_TRANS_MODE 条件编译结束

#if TCFG_LP_TOUCH_KEY_ENABLE  // 仅在启用低功耗触摸按键方案时才引用触摸按键接口
#include "asm/lp_touch_key_api.h"  // 低功耗触摸按键驱动接口，提供开机/唤醒按键状态查询
#endif  // TCFG_LP_TOUCH_KEY_ENABLE 条件编译结束

#define LOG_TAG             "[APP]"  // 日志打印前缀，便于在串口日志中区分本文件的输出
#define LOG_ERROR_ENABLE  // 打开 error 级别日志
#define LOG_DEBUG_ENABLE  // 打开 debug 级别日志
#define LOG_INFO_ENABLE  // 打开 info 级别日志
#define LOG_CLI_ENABLE  // 打开 cli 调试日志
#include "debug.h"  // 日志宏实现头文件，必须放在上面 LOG_xxx 开关宏之后才生效

/*任务列表 */
/**
 * @brief  系统任务(线程)描述表，内核启动时按此表创建所有常驻任务
 * @note   每项格式：{线程名, 优先级(数值越大优先级越高), CPU 核编号, 任务栈大小(单位:字), 消息队列长度}
 *         栈和消息队列都直接占 RAM，按实际需要给足即可，不要盲目放大
 */
const struct task_info task_info_table[] = {
#if LE_AUDIO_MIX_MIC_EFFECT_EN  // LE Audio 与本机 MIC 音效混合使用时负载更高，app_core 栈需要翻倍
    {"app_core",            1,     0,   1024 * 2,   768 },  // 应用主线程：运行 app_task_loop，负责模式切换与消息分发
#else  // 未开启 LE Audio MIC 混音时用较小的栈以省 RAM
    {"app_core",            1,     0,   1024,   768 },  // 应用主线程：运行 app_task_loop，负责模式切换与消息分发
#endif  // LE_AUDIO_MIX_MIC_EFFECT_EN 条件编译结束
    {"btctrler",            4,     0,   512,   512 },  // 蓝牙控制器线程：处理基带/射频时序等实时性要求高的任务
    {"btencry",             1,     0,   512,   128 },  // 蓝牙加密线程：处理协议栈的加解密运算
#if (BT_FOR_APP_EN)  // 蓝牙支持应用层自定义收发数据时，协议栈需要更大栈
    {"btstack",             3,     0,   1024,  256 },  // 蓝牙协议栈主线程：处理 HFP/A2DP/SPP 等 profile 状态机
#else  // 普通配置下的蓝牙协议栈线程
    {"btstack",             3,     0,   768,   256 },  // 蓝牙协议栈主线程：处理 HFP/A2DP/SPP 等 profile 状态机
#endif  // BT_FOR_APP_EN 条件编译结束
    {"jlstream",            3,     0,  768,   128 },  // 音频流框架线程：负责音频节点链的调度与运行
    {"jlstream_0",          5,     0,  768,   0 },  // 音频流子线程 0：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_1",          5,     0,  768,   0 },  // 音频流子线程 1：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_2",          5,     0,  768,   0 },  // 音频流子线程 2：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_3",          5,     0,  768,   0 },  // 音频流子线程 3：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_4",          5,     0,  768,   0 },  // 音频流子线程 4：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_5",          5,     0,  768,   0 },  // 音频流子线程 5：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_6",          5,     0,  768,   0 },  // 音频流子线程 6：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_7",          5,     0,  768,   0 },  // 音频流子线程 7：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_8",          5,     0,  768,   0 },  // 音频流子线程 8：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_9",          5,     0,  768,   0 },  // 音频流子线程 9：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_a",          5,     0,  768,   0 },  // 音频流子线程 a：可并行跑独立的音频节点链，分摊解码/音效负载
    {"jlstream_b",          5,     0,  768,   0 },  // 音频流子线程 b：可并行跑独立的音频节点链，分摊解码/音效负载

#if defined(TCFG_VIRTUAL_SURROUND_EFF_MODULE_NODE_ENABLE) && TCFG_VIRTUAL_SURROUND_EFF_MODULE_NODE_ENABLE  // 只有开启虚拟环绕音效节点时才需要 media 线程
    /*virtual surround pro*/
    {"media0",          5,     0,  1024,   0 },  // 虚拟环绕音效计算线程 0：运算量大，必须给足栈
    {"media1",          5,     0,  1024,   0 },  // 虚拟环绕音效计算线程 1：运算量大，必须给足栈
    {"media2",          5,     0,  1024,   0 },  // 虚拟环绕音效计算线程 2：运算量大，必须给足栈
#endif  // 虚拟环绕音效节点使能条件编译结束

#if (TCFG_BT_SUPPORT_LHDC)  // 支持 LHDC 高清编码时，解码线程栈需要加大
    {"a2dp_dec",            4,     0,  512 + 256,   0 },  // A2DP 解码线程：把蓝牙收到的 SBC/AAC/LHDC 码流解码成 PCM
#else  // 不支持 LHDC 时解码线程栈可以小一些
    {"a2dp_dec",            4,     0,  512,   0 },  // A2DP 解码线程：把蓝牙收到的 SBC/AAC/LHDC 码流解码成 PCM
#endif  // TCFG_BT_SUPPORT_LHDC 条件编译结束
    /*
    *注意：优先级数值越大越高，file_dec(4) 实际高于 jlstream(3)。
    *原注释"优先级低于jlstream"是早期 jlstream=5 时的遗留，与现表不符，勿据此调整数值。
    */
    {"file_dec",            4,     0,  640,   0 },  // 文件解码线程：读取文件并解码，优先级高于 jlstream(3)
    {"file_cache",          6,     0,  512,   0 },  // 文件缓存线程：预读文件数据到缓存，减少解码时的等待
    {"write_file",		    5,	   0,  512,   0 },  // 文件写入线程：录音、参数保存等写文件操作，避免阻塞主流程


    /* 麦克风音效任务优先级要高 */
    {"mic_effect1",         6,     1,  768,   0 },  // 麦克风音效处理线程 1：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect2",         6,     1,  768,   0 },  // 麦克风音效处理线程 2：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect3",         6,     1,  768,   0 },  // 麦克风音效处理线程 3：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect4",         6,     1,  768,   0 },  // 麦克风音效处理线程 4：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect5",         6,     1,  768,   0 },  // 麦克风音效处理线程 5：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect6",         6,     1,  768,   0 },  // 麦克风音效处理线程 6：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect7",         6,     1,  768,   0 },  // 麦克风音效处理线程 7：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect8",         6,     1,  768,   0 },  // 麦克风音效处理线程 8：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effect9",         6,     1,  768,   0 },  // 麦克风音效处理线程 9：优先级高于 jlstream，保证录音/通话音效实时
    {"mic_effecta",         6,     1,  768,   0 },  // 麦克风音效处理线程 a：优先级高于 jlstream，保证录音/通话音效实时

    /*无线mic任务*/
    {"wl_mic_effect1",      6,     1,  512,   0 },  // 无线麦克风音效处理线程 1：处理无线 MIC 收到的音频音效
    {"wl_mic_effect2",      6,     1,  512,   0 },  // 无线麦克风音效处理线程 2：处理无线 MIC 收到的音频音效
    {"wl_mic_effect3",      6,     1,  768,   0 },  // 无线麦克风音效处理线程 3：给足栈以承载更重的音效运算
    {"wl_mic_effect4",      6,     1,  768,   0 },  // 无线麦克风音效处理线程 4：给足栈以承载更重的音效运算

    /*
     *为了防止dac buf太大，通话一开始一直解码，
     *导致编码输入数据需要很大的缓存，这里提高编码的优先级
     */
    {"audio_enc",           6,     0,   768,   128 },  // 音频编码线程：通话/录音上行编码，提高优先级避免编码输入缓存不足
    {"aec",					2,	   1,   768,   128 },  // AEC 回声消除线程：优先级高且不可被抢占，保证参考信号严格对齐
#if (defined(TCFG_HOWLING_AHS_NODE_ENABLE) && TCFG_HOWLING_AHS_NODE_ENABLE)  // 只有开启啸叫抑制(AHS)节点时才创建该线程
    {"ahs",					6,	   1,   768,   0 }, //与mic_effect线程同优先级
#endif  // TCFG_HOWLING_AHS_NODE_ENABLE 条件编译结束

    {"aec_dbg",				3,	   0,   512,   128 },  // AEC 调试数据采集线程，仅在调试时使用
    {"update",				1,	   0,   512,   0   },  // 固件升级线程：擦写 flash、接收升级数据
    {"tws_ota",				2,	   0,   256,   0   },  // TWS 对耳 OTA 线程：把升级数据同步发送给对耳
    {"tws_ota_msg",			2,	   0,   256,   128 },  // TWS OTA 消息线程：处理对耳升级过程中的交互消息
    {"dw_update",		 	2,	   0,   256,   128 },  // 双备份(dw)升级线程：处理双 bank 升级相关操作
    {"aud_capture",         4,     0,   512,   256 },  // 音频数据抓取线程：把音频数据抓取出来供调试分析
    {"data_export",         5,     0,   512,   256 },  // 数据导出线程：把采集到的数据通过串口/USB 导出
    {"anc",                 3,     0,   512,   128 },  // ANC 主动降噪算法线程
    {"pmu_task",            6,      0,  256,   128 },  // PMU 电源管理线程：处理充电、低电、唤醒等事件
    {"dac",                 2,     0,   256,   128 },  // DAC 输出线程：优先级高，保证音频输出不断音
#if defined(TCFG_SPECTRUM_NODE_ENABLE) && TCFG_SPECTRUM_NODE_ENABLE  // 只有开启频谱显示节点时才需要创建频谱线程
    {"spec0",               3,     1,   512,   128  },  // 频谱分析线程 0：为 LED/UI 频谱显示提供数据
    {"spec1",               3,     1,   512,   128  },  // 频谱分析线程 1：为 LED/UI 频谱显示提供数据
    {"spec2",               3,     1,   512,   128  },  // 频谱分析线程 2：为 LED/UI 频谱显示提供数据
    {"spec3",               3,     1,   512,   128  },  // 频谱分析线程 3：为 LED/UI 频谱显示提供数据
#endif  // TCFG_SPECTRUM_NODE_ENABLE 条件编译结束
#if defined(TCFG_SPECTRUM_ADVANCE_NODE_ENABLE) && TCFG_SPECTRUM_ADVANCE_NODE_ENABLE  // 开启增强频谱节点时才有下面这些频谱线程
    {"spec_adv0",           3,     1,   512,   128  },  // 增强频谱分析线程 0：支持更多频点，供灯效使用
    {"spec_adv1",           3,     1,   512,   128  },  // 增强频谱分析线程 1：支持更多频点，供灯效使用
    {"spec_adv2",           3,     1,   512,   128  },  // 增强频谱分析线程 2：支持更多频点，供灯效使用
    {"spec_adv3",           3,     1,   512,   128  },  // 增强频谱分析线程 3：支持更多频点，供灯效使用
#endif  // TCFG_SPECTRUM_ADVANCE_NODE_ENABLE 条件编译结束

#if RCSP_MODE  // 只有开启 RCSP(手机 APP 互联协议)时才创建对应线程
    {"rcsp",		    	4,	   0,   768,   128 },  // RCSP 协议线程：处理与手机 APP 的数据交互
#if RCSP_FILE_OPT  // 开启 RCSP 文件传输功能时额外创建
    {"rcsp_file_bs",		    	1,	   0,   768,   128 },  // RCSP 文件传输线程：处理文件收发
#endif  // RCSP_FILE_OPT 条件编译结束
#endif  // RCSP_MODE 条件编译结束
#if TCFG_KWS_VOICE_RECOGNITION_ENABLE  // 只有开启语音唤醒(KWS)时才创建
    {"kws",                 2,     0,   256,   64  },  // 语音唤醒关键词识别线程：栈小但优先级高，保证识别实时
#endif  // TCFG_KWS_VOICE_RECOGNITION_ENABLE 条件编译结束
    {"usb_stack",          	1,     0,   512,   128 },  // USB 协议栈线程：处理 USB 枚举与端点数据收发
#if (THIRD_PARTY_PROTOCOLS_SEL & (GFPS_EN | REALME_EN | TME_EN | DMA_EN | GMA_EN))  // 选用了第三方互联协议(GFPS/Realme/TME/DMA/GMA)时才需要该线程
    {"app_proto",           2,     0,   768,   64  },  // 第三方互联协议处理线程
#endif  // 第三方互联协议条件编译结束
    {"ui",                  3,     0,   1024,  1024  },  // UI 线程：负责界面刷新，栈和消息队列都给得较大
    {"touch_task",	2,     0,   512,   0  },  // 触摸按键扫描线程：负责触摸检测与按键事件上报
#if (TCFG_DEV_MANAGER_ENABLE)  // 开启设备管理功能时才需要该线程
    {"dev_mg",           	3,     0,   512,   512 },  // 设备管理线程：处理设备上线/下线事件
#endif  // TCFG_DEV_MANAGER_ENABLE 条件编译结束

#if (TCFG_PWMLED_ENABLE)  // 开启 PWM 灯效驱动时才需要该线程
    {"led_driver",         	6,     0,   256,   128 },  // LED 驱动线程：刷新 PWM 占空比实现呼吸/流水灯效
#endif  // TCFG_PWMLED_ENABLE 条件编译结束

    {"audio_vad",           1,     1,   512,   128 },  // 语音活动检测(VAD)线程：用于自动录音/省电判断
#if TCFG_KEY_TONE_EN  // 开启按键音时才需要该线程
    {"key_tone",            5,     0,   256,   32  },  // 按键音线程：按键音异步播放，不阻塞按键响应
#endif  // TCFG_KEY_TONE_EN 条件编译结束
#if (THIRD_PARTY_PROTOCOLS_SEL & TUYA_DEMO_EN)  // 选用涂鸦(Tuya)方案时才有下面两个线程
    {"user_deal",           7,     0,   512,   512 },//定义线程 tuya任务调度
    {"dw_update",           2,     0,   256,   128 },  // 涂鸦方案下的双备份升级线程
#endif  // TUYA_DEMO_EN 条件编译结束
#if (TCFG_UPDATE_UART_IO_EN)  // 开启串口(UART)升级时才需要该线程
    {"uart_update",	        1,	   0,   768,   512	},  // 串口升级线程：通过 UART 接收升级数据
#endif  // TCFG_UPDATE_UART_IO_EN 条件编译结束
#if (CONFIG_UPDATE_MUTIL_CPU_UART)  // 多 CPU 方案通过 UART 交互升级时才需要该线程
    {"update_interactive_uart",   1,  0,   768,   512	},  // 多 CPU 升级交互线程：与其它 CPU 交互升级状态
#endif  // CONFIG_UPDATE_MUTIL_CPU_UART 条件编译结束
    {"periph_demo",       3,     0,   512,   0 },  // 外设示例/测试线程
    {"CVP_RefTask",	        4,	   0,   256,   128	},  // CVP(通话降噪)参考数据任务
    {"trim_task",	        4,	   0,   256,   128	},  // trim 校准值处理线程：读取并应用芯片校准参数
#if (TCFG_LLNS_DNS_NODE_ENABLE)  // 开启 LLNS/DNS 降噪节点时才需要该线程
    {"llns_dns",	        4,	   0,   256,   128	},  // LLNS/DNS 降噪算法线程 0
    {"llns_dns1",	        4,	   0,   256,   128	},  // LLNS/DNS 降噪算法线程 1
#endif  // TCFG_LLNS_DNS_NODE_ENABLE 条件编译结束
    {0, 0},  // 表尾结束标志：内核遍历到 {0,0} 就停止，不能删除
};  // 任务表定义结束


APP_VAR app_var;  // 应用全局变量：开机/关机原因、是否播放开机音等全局状态都放在这里
static u16 mode_retry_timer = 0xff;  // 模式切换重试定时器 id，0xff 表示当前没有待重试的切换
static bool curr_mode_exiting = false;  // 标记当前模式是否正在退出中，防止退出过程中又重复进入同一模式

/**
 * @brief  系统休眠前确认可以休眠的时长，决定系统能否长时间休眠
 * @param  无
 * @return 1:Endless Sleep(无限期休眠)；0:100ms 后唤醒；其它值:指定毫秒后唤醒
 * @note   弱函数，用户工程可重写；充电配置不同返回值也不同
 */
__attribute__((weak))  // 弱符号：允许用户工程重新实现该函数覆盖默认逻辑
int eSystemConfirmStopStatus(void)
{
    /* 系统进入在未来时间里，无任务超时唤醒，可根据用户选择系统停止，
     * 或者系统定时唤醒(100ms)，或自己指定唤醒时间
     * return:
     *   1:Endless Sleep
     *   0:100 ms wakeup
     *   other: x ms wakeup
     */
#if TCFG_CHARGE_POWERON_ENABLE  // 支持充电开机时，系统按 100ms 周期唤醒，不做长时间休眠判断
    return 0;  // 返回 0 表示 100ms 后自动唤醒一次，保持系统能及时响应
#else  // 不支持充电开机时，需要按充电状态决定能否长时间休眠

#if TCFG_CHARGE_ENABLE  // 开启充电功能时才需要做充满判断
    if (get_charge_full_flag()) {  // 已经充满：为省电不必再保持 100ms 周期唤醒
#if (!TCFG_RECHARGE_ENABLE)  // 不支持重新充电时，充满即可彻底关机
        power_set_soft_poweroff();  // 进入软关机彻底断电，避免充满后继续耗电
#endif  // TCFG_RECHARGE_ENABLE 条件编译结束
        return 1;  // 返回 1 表示进入 Endless Sleep(无限期休眠)，只在外部事件发生时唤醒
    } else  // 未充满或需要重新充电时的分支
#endif  // TCFG_CHARGE_ENABLE 条件编译结束
    {
        return 0;  // 未充满则 100ms 唤醒一次，继续检测充电状态
    }
#endif  // TCFG_CHARGE_POWERON_ENABLE 条件编译结束
}

/**
 * @brief  返回 C 库使用的 errno 存储地址
 * @param  无
 * @return 指向静态 errno 变量的指针
 * @note   C 库要求该符号必须存在，用 __attribute__((used)) 防止被链接器优化删除
 */
__attribute__((used))  // 告诉编译器保留该符号，避免被优化掉(库函数会引用它)
int *__errno()
{
    static int err;  // C 库需要一块可写的 errno 存储，这里用静态变量模拟
    return &err;  // 返回 errno 的存储地址
}

/**
 * @brief  初始化应用全局变量 app_var 的默认值
 * @param  无
 * @return 无
 * @note   只设置默认需要播放开机音，其余字段由后续流程按需填写
 */
void app_var_init(void)
{
    app_var.play_poweron_tone = 1;  // 默认上电要播放开机音，复位/出仓等场景会在后续流程中置 0
}


/**
 * @brief  查询开机键当前是否处于按下状态
 * @param  无
 * @return 非 0 表示开机键按下；0 表示未按下或当前没有配置开机键
 * @note   按实际配置的按键方案(AD/IO/低功耗触摸)选择对应的查询接口
 */
u8 get_power_on_status(void)
{
#if TCFG_ADKEY_ENABLE  // AD 按键方案：用 AD 采样值判断开机键是否按下
    return is_adkey_press_down();  // 返回 AD 开机键按下状态：非 0 表示按下
#endif  // TCFG_ADKEY_ENABLE 条件编译结束

#if TCFG_IOKEY_ENABLE  // IO 按键方案：直接读取 IO 电平判断开机键
    return is_iokey_press_down();  // 返回 IO 开机键按下状态：非 0 表示按下
#endif  // TCFG_IOKEY_ENABLE 条件编译结束

#if TCFG_LP_TOUCH_KEY_ENABLE  // 低功耗触摸按键方案：由触摸驱动给出开机状态
    return lp_touch_key_power_on_status();  // 返回触摸开机键状态：非 0 表示被触摸
#endif  // TCFG_LP_TOUCH_KEY_ENABLE 条件编译结束

    return 0;  // 以上按键方案都没有开启，视为没有开机键按下
}


/**
 * @brief  轮询检测开机键，按住足够久才确认开机，否则按误触处理
 * @param  无
 * @return 无
 * @note   循环内必须喂狗；按键中途松开会直接软关机，只有确认开机才返回
 */
void check_power_on_key(void)
{
    u32 delay_10ms_cnt = 0;  // 统计开机键持续按下的时间，单位为 10ms

    while (1) {  // 死循环轮询开机键，直到确认开机或判定误触关机
        wdt_clear();  // 喂狗：本循环耗时可能超过看门狗超时时间，必须定时清狗
        os_time_dly(1);  // 延时 1 个 tick(10ms)，形成 10ms 的采样周期

        if (get_power_on_status()) {  // 检测到开机键仍被按下(非 0 即为按下)
            putchar('+');  // 串口打印 + 号，方便用日志观察开机键检测过程
            delay_10ms_cnt++;  // 按下计时加 1，即累计 10ms
            if (delay_10ms_cnt > 70) {  // 持续按下超过 700ms 即认为用户确实想开机
                app_var.poweron_reason = SYS_POWERON_BY_KEY;  // 记录开机原因为按键开机，供上层决定是否播开机音等
                return;  // 开机条件已满足，退出轮询让流程继续往下走
            }
        } else {  // 按键已松开，说明是误触或短按，不应开机
            log_info("enter softpoweroff\n");  // 打印日志，便于定位按键松开后自动关机的问题
            delay_10ms_cnt = 0;  // 清零计时，避免残留值影响下次判断
            app_var.poweroff_reason = SYS_POWEROFF_BY_KEY;  // 记录关机原因为按键误触
            power_set_soft_poweroff();  // 立即软关机(该函数不会返回)
        }
    }
}


/**
 * @brief  查询当前是否处于充电(充电器在线)状态
 * @param  无
 * @return 非 0 表示充电在线；0 表示不在充电
 * @note   弱函数，SDK 默认返回 0，具体板子需按实际充电检测电路重写
 */
__attribute__((weak))  // 弱符号：不同板子可自行实现充电在线检测
u8 get_charge_online_flag(void)
{
    return 0;  // 默认认为不在充电，具体板子需按实际充电检测 GPIO 重写
}

/**
 * @brief  开机前判断本次开机的来源，决定是否继续开机以及是否播放开机音
 * @param  update 非 0 表示本次开机来自升级流程，此时跳过按键检测
 * @return 无
 * @note   出仓开机、软件复位开机等场景直接放行；需要按键开机时进入轮询检测
 */
/*充电拔出,CPU软件复位, 不检测按键，直接开机*/
static void app_poweron_check(int update)
{
#if (CONFIG_BT_MODE == BT_NORMAL)  // 只有普通蓝牙(非 BLE-only 等)方案才需要这套开机检测流程
    if (!update && cpu_reset_by_soft()) {  // 非升级流程且是软件复位(如充电拔出引起的复位)则直接开机
        app_var.play_poweron_tone = 0;  // 该场景用户并没有按键操作，不播放开机音
        return;  // 直接返回，跳过后续按键检测
    }

#if TCFG_CHARGE_ENABLE  // 开启充电功能时才需要判断充电唤醒
    if (is_ldo5v_wakeup()) {  // 本次唤醒来自 LDO5V，说明是充电插入/拔出事件
#if TCFG_CHARGE_OFF_POWERON_EN  // 配置为允许充电拔出开机时
        app_var.play_poweron_tone = 0;  // 出仓开机不播开机音，避免在仓内反复响
        app_var.poweron_reason = SYS_POWERON_BY_OUT_BOX;  // 记录开机原因为出仓(拔出充电)
        return;  // 出仓开机不需要再检测按键
#else  // 未配置出仓开机时，拔出充电就直接关机
        //拔出关机
        power_set_soft_poweroff();  // 拔出充电后立即软关机，不再进入正常开机流程
#endif  // TCFG_CHARGE_OFF_POWERON_EN 条件编译结束

    }
#endif  // TCFG_CHARGE_ENABLE 条件编译结束

#if TCFG_AUTO_POWERON_ENABLE  // 配置为自动开机(上电即开机)时无需检测按键
    return;  // 直接返回，继续走正常开机流程
#endif  // TCFG_AUTO_POWERON_ENABLE 条件编译结束

    check_power_on_key();  // 需要按键开机：轮询开机键，按住足够久才继续开机

#endif  // CONFIG_BT_MODE == BT_NORMAL 条件编译结束
}



/**
 * @brief  板级初始化入口，由具体板子实现 GPIO/外设的初始化
 * @param  无
 * @return 无
 * @note   弱函数，SDK 默认空实现，用户工程重新实现即可生效
 */
__attribute__((weak))
void board_init()
{

}

/**
 * @brief  芯片 trim(出厂校准)相关处理入口
 * @param  无
 * @return 无
 * @note   弱函数，SDK 默认空实现，用户可按需重写
 */
__attribute__((weak))
void arch_trim()
{

}

/**
 * @brief  遍历版本段并打印所有版本字符串
 * @param  无
 * @return 无
 * @note   版本段由链接脚本的 __VERSION_BEGIN/__VERSION_END 界定，每个条目带 4 字节头部
 */
static void app_version_check()
{
    puts("=================Version===============\n");  // 打印版本信息分隔线，方便在串口日志中定位
    for (char *version = __VERSION_BEGIN; version < __VERSION_END;) {  // 遍历链接脚本版本段内的所有版本字符串
        version += 4;  // 跳过每个版本条目头部的 4 字节信息，指向版本字符串的首字节
        printf("%s\n", version);  // 打印一条版本字符串(如 SDK 版本、工程版本)
        version += strlen(version) + 1;  // 跳过本字符串长度与结尾 0，指向下一个版本条目
    }
    puts("=======================================\n");  // 打印版本信息结束分隔线
}

/**
 * @brief  应用任务初始化：完成系统/驱动/模块初始化，并确定首个要进入的模式
 * @param  无
 * @return 首个要进入的模式对象指针，不会为 NULL
 * @note   初始化有先后依赖(文件系统→配置文件→按键→设备管理→UI)，不要随意调整顺序
 */
static struct app_mode *app_task_init()
{
    app_var_init();  // 初始化 app_var 默认值(默认需要播开机音)
    app_version_check();  // 开机先打印版本号，便于确认烧录的固件版本

#if !(defined(CONFIG_CPU_BR56) || defined(CONFIG_CPU_BR50))  // BR56/BR50 平台没有该文件系统，需要排除
    sdfile_init();  // 初始化 SD/TF 卡文件系统，为读配置、播文件做准备
    syscfg_tools_init();  // 初始化系统配置工具，用于读写配置区
#endif  // CONFIG_CPU_BR56/BR50 排除条件结束
#if (defined(TCFG_DEBUG_DLOG_ENABLE) && TCFG_DEBUG_DLOG_ENABLE)  // 开启 dlog 离线日志功能时才初始化
    dlog_init();  // 初始化 dlog 日志模块，把日志写入 flash 或串口
#endif  // TCFG_DEBUG_DLOG_ENABLE 条件编译结束

    do_early_initcall();  // 执行 early 阶段的初始化项，越早越好(时钟、引脚等)
    board_init();  // 板级初始化：由具体板子实现的 GPIO/外设配置
    do_platform_initcall();  // 执行平台级初始化项(平台驱动)


    cfg_file_parse(0);  // 解析配置文件，把音量、模式等用户参数载入内存
    key_driver_init();  // 初始化按键驱动，注册按键扫描任务

    key_wakeup_init();  // 初始化按键唤醒功能，使休眠时按键可以唤醒系统

    do_initcall();  // 执行普通初始化项(应用层驱动)
    do_module_initcall();  // 执行模块级初始化项(音频/蓝牙等模块)
    do_late_initcall();  // 执行最后阶段初始化项，此时依赖的模块都已就绪

    dev_manager_init();  // 初始化设备管理器，建立设备上线/下线管理机制

#if TCFG_UI_ENABLE  // 开启 UI 功能时才初始化界面
    UI_INIT((void *)&ui_cfg_data);  // 用界面配置数据初始化 UI 模块
#endif /* #if TCFG_UI_ENABLE */

#if (TCFG_TOUCH_PANEL_ENABLE && TCFG_TP_IT7259E_ENABLE)  // 使用 IT7259E 触摸屏时才初始化
    void it7259e_init();  // 局部声明：IT7259E 触摸屏初始化函数，放在此处避免污染头文件
    it7259e_init();  // 初始化 IT7259E 触摸屏
#endif  // 触摸屏条件编译结束

#if TCFG_APP_RTC_EN  // 开启 RTC(闹钟)功能时才初始化闹钟
    alarm_init();  // 初始化闹钟模块，恢复用户已设置的闹钟
#endif  // TCFG_APP_RTC_EN 条件编译结束

    int update = 0;  // 升级结果标志，非 0 表示本次开机来自升级流程
    if (CONFIG_UPDATE_ENABLE) {  // 编译支持升级功能时才处理升级结果
        update = update_result_deal();  // 处理升级结果，返回是否刚完成升级
    }

#if (TCFG_MC_BIAS_AUTO_ADJUST && TCFG_AUDIO_ADC_ENABLE)  // 开启 MIC 偏置自动校准且使能 ADC 时才需要校准
    mic_capless_trim_init(update);  // 初始化 MIC 免电容方案的偏置校准，升级后校准参数可能需要重调
#endif  // MIC 偏置校准条件编译结束

    app_var.start_time = jiffies_msec();  // 记录系统启动时间，供后续统计运行时长/超时判断使用

    int msg[4] = { MSG_FROM_APP, APP_MSG_GOTO_MODE, 0, 0 };  // 构造一条切到指定模式的内部消息：来源/消息类型/模式名/参数

    //仅“充电时不允许开机”才进入充电Idle；允许开机充电时继续走正常开机流程并进入蓝牙模式
    if (get_charge_online_flag()  // 正在充电，且配置为充电时不允许开机，则只进入充电 IDLE
#if TCFG_CHARGE_ENABLE  // 只有开启充电功能时，充电开机配置项才有效
        && (TCFG_CHARGE_POWERON_ENABLE == 0)  // 配置为充电时不允许开机才走充电 IDLE 分支
#endif  // TCFG_CHARGE_ENABLE 条件编译结束
       ) {  // 充电中且配置为不允许充电开机，条件成立进充电 IDLE
#if(TCFG_SYS_LVD_EN == 1)  // 开启低压检测时，充电 IDLE 下也要做电压检测
        vbat_check_init();  // 初始化电池电压检测，便于低电判断与显示
#endif  // TCFG_SYS_LVD_EN 条件编译结束
        msg[2] = APP_MODE_IDLE;  // 目标模式设为 IDLE 模式
        msg[3] = IDLE_MODE_CHARGE;  // IDLE 子状态设为充电中，界面/灯效按充电状态呈现
    } else {  // 否则走正常开机流程
#if TCFG_APP_DSP_EN  // 开启 DSP 模式时，开机默认直接进入 DSP 模式
        msg[2] = APP_MODE_DSP;  // 目标模式设为 DSP 模式
#else  // 没有 DSP 模式则先进入开机模式
        msg[2] = APP_MODE_POWERON;  // 目标模式设为先进入 POWERON 模式，由它决定后续跳转

#endif  // TCFG_APP_DSP_EN 条件编译结束
#if(TCFG_SYS_LVD_EN == 1)  // 开启低压检测时先检查开机电压
        check_power_on_voltage();  // 检查电池电压，电量过低时不允许开机
#endif  // TCFG_SYS_LVD_EN 条件编译结束
        app_poweron_check(update);  // 检测开机方式(按键/出仓/复位)，决定是否开机、是否播开机音
        app_send_message(APP_MSG_POWER_ON, 0);  // 向应用层发送开机消息，通知各模块做开机动作
    }

#if TCFG_CHARGE_ENABLE  // 开启充电功能时才设置充电事件标志
    set_charge_event_flag(1);  // 允许充电事件上报，后续才能收到充电插入/拔出消息
#endif  // TCFG_CHARGE_ENABLE 条件编译结束

#if TCFG_DYNAMIC_SWITCHING_IOVDDM_ENABLE  // 开启 IOVDDM 动态切换(LDO 电压自适应)时才需要调整
    miovdd_adaptive_adjustment();  // 根据负载自适应调整 IOVDDM 电压，兼顾功耗与稳定性
#endif  // TCFG_DYNAMIC_SWITCHING_IOVDDM_ENABLE 条件编译结束


#if LEA_DUAL_STREAM_MERGE_TRANS_MODE && (SURROUND_SOUND_FIX_ROLE_EN == 0)  // 环绕声方案且角色不固定时，才需要在这里按客户需求设定角色
    //环绕声项目
    //如果是不固定角色，客户需要根据自己的需求在此设置角色
    y_printf("Surround Sound no fix role, Need Set role in this!\n");  // 提示客户必须自行设定环绕声角色，否则无法进入正确的收发模式
    set_surround_sound_role(SURROUND_SOUND_ROLE_MAX);	//需要在这里设置角色
#endif  // LE Audio 双流合并传输/环绕声角色条件编译结束

    arch_trim();  // 执行 trim 校准流程(壳体内是弱函数，可被用户重写)

    struct app_mode *mode;  // 保存即将进入的模式对象指针
    mode = app_mode_switch_handler(msg);  // 解析刚才构造的消息，得到真正可以进入的模式
    ASSERT(mode != NULL);  // 模式指针不能为空，否则后续解引用会死机，故用断言拦截
    return mode;  // 返回要进入的模式，供主循环使用
}

/**
 * @brief  阻塞等待一条有效的应用层消息
 * @param  msg 收到的消息内容(4 个 int)；max_num msg 缓冲区能容纳的消息个数
 * @return 1 表示取到有效消息；0 表示未取到(正常流程不会走到)
 * @note   非消息队列唤醒的事件会被丢弃并继续等待
 */
static int app_core_get_message(int *msg, int max_num)
{
    while (1) {  // 只接受应用层消息，其它唤醒事件丢弃后继续等待
        int res = os_taskq_pend(NULL, msg, max_num);  // 阻塞等待本任务的消息队列，最多取出 max_num 条
        if (res != OS_TASKQ) {  // 不是来自消息队列的唤醒(如信号量/超时)，不作为应用消息处理
            continue;  // 继续等待下一条消息
        }
        if (msg[0] & Q_MSG) {  // 消息首字段带 Q_MSG 标记，确认是合法的队列消息
            return 1;  // 取到有效消息，返回成功
        }
    }
    return 0;  // 正常流程不会执行到这里，与返回 1 配对保持函数返回值完整
}

static int g_mode_switch_arg;  // 保存模式切换参数(如 IDLE 子状态)，重试时需要用
static int g_mode_switch_msg[2];  // 保存触发切换的原始消息，退出模式失败后靠它重新投递

/**
 * @brief  模式退出等待超时后的重试回调，重新投递一次模式切换消息
 * @param  _arg 定时器回调参数，未使用
 * @return 无
 * @note   运行在高精度定时器/中断上下文，只做消息投递，不能做耗时操作
 */
static void retry_goto_mode_in_irq(void *_arg)
{
    mode_retry_timer = 0xff;  // 定时器已触发，清空 id 表示当前没有待重试的计时
    if (g_mode_switch_msg[0] == APP_MSG_GOTO_MODE) {  // 原始消息是切到指定模式，需要连模式名一起重新发送
        app_send_message2(g_mode_switch_msg[0], g_mode_switch_msg[1], g_mode_switch_arg);  // 重发带两个参数的模式切换消息
    } else {  // 其它消息(如下一个模式)只需一个参数
        app_send_message(g_mode_switch_msg[0], g_mode_switch_arg);  // 重发单参数的模式切换消息，参数沿用之前保存的切换参数
    }
}

/**
 * @brief  处理模式切换消息，找出真正可以进入的模式
 * @param  msg 应用层消息：msg[1] 为消息类型，msg[2]/msg[3] 为模式名与切换参数
 * @return 可以进入的模式指针；返回 NULL 表示本次不需要切换
 * @note   当前模式退出未完成时会挂定时器重试，避免模式切换流程被打断
 */
struct app_mode *app_mode_switch_handler(int *msg)
{
    int arg;  // 模式切换参数，含义由具体模式定义(如 IDLE 子状态)
    struct app_mode *next_mode, *traverse_first;  // next_mode 为目标模式；traverse_first 为遍历起点，用于判断是否遍历完一轮

    if (msg[0] != MSG_FROM_APP) {  // 只处理应用层内部消息，其它来源的消息不负责模式切换
        return NULL;  // 返回 NULL 表示不做模式切换
    }

    switch (msg[1]) {  // 按消息类型区分切指定模式还是切下一个模式
    case APP_MSG_GOTO_MODE:  // 切到消息中指定的模式
        arg = msg[3];  // 第 3 个字段携带切换参数
        /*判断当前是否已经处于GOTO MODE希望切换的任务，如果是则不反复切换*/
        if (app_get_current_mode() && app_get_current_mode()->name == msg[2]) {  // 目标模式就是当前正在运行的模式，无需切换
            if (curr_mode_exiting == false) {       //这里为了处理正在退出当前模式，但是流程上又post了消息想重新进入的情况
                return NULL;  // 当前模式并未在退出，直接忽略这次重复的切换请求
            }
        }
        next_mode = app_get_mode_by_name(msg[2]);  // 按模式名在模式表中查找模式对象
        break;  // 切指定模式分支结束
    case APP_MSG_GOTO_NEXT_MODE:  // 切到当前模式的下一个模式(按键切模式用)
        arg = msg[2];  // 该消息把参数放在第 2 个字段
        next_mode = app_get_next_mode();  // 取当前模式在模式表中的下一个模式
        if (next_mode == NULL || app_get_current_mode() == next_mode) {  // 没有下一个模式，或下一个模式就是自己，则不需要切换
            return NULL;  // 忽略这次切换
        }
        break;  // 切下一个模式分支结束
    default:  // 其它消息类型不归本函数处理
        return NULL;  // 返回 NULL 交由上层决定如何处理
    }

    g_mode_switch_arg = arg;  // 记录切换参数，模式退出失败重试时要用
    g_mode_switch_msg[0] = msg[1];  // 记录消息类型，供重试函数判断该用哪个发送接口
    g_mode_switch_msg[1] = msg[2];  // 记录目标模式名，供重试时重新查找模式对象

#if TCFG_APP_BT_EN && TCFG_BT_BACKGROUND_ENABLE  // 开启蓝牙后台模式时需要特殊处理：蓝牙未初始化就先记录待切模式
    if (!bt_check_already_initializes()) {          //如果是后台使能蓝牙还没初始化，需要先记录切换的模式，等到蓝牙初始化完成之后再切回去
        if (next_mode->name != APP_MODE_BT && next_mode->name != APP_MODE_POWERON && next_mode->name != APP_MODE_IDLE) {  // 目标是真正的业务模式才需要延迟切换(蓝牙/开机/IDLE 自身除外)
            bt_background_set_switch_mode(next_mode->name);  // 先记录用户想切到的模式，等蓝牙初始化完成后再切过去
            if (app_get_current_mode()->name == APP_MODE_POWERON) {  // 当前还在开机模式，可以先进蓝牙模式把蓝牙初始化起来
                next_mode =  app_get_mode_by_name(APP_MODE_BT);  // 改为先进入蓝牙模式，完成蓝牙初始化
            } else {  // 当前不在开机模式，不能立刻切换
                return NULL;  // 先不切模式，等蓝牙初始化完成后由后台逻辑切回记录的模式
            }
        }
    }
#endif  // 蓝牙后台条件编译结束

    /*
     * 循环检查下一个模式是否可以进入
     */
    traverse_first = next_mode;  // 记录遍历起点，用于检测是否已经遍历完一轮
    do {  // 逐个尝试模式表中的模式，直到找到能进入的为止
        if (app_try_enter_mode(next_mode, arg)) {  // 尝试进入该模式，成功则跳出遍历
            break;  // 已找到可进入的模式，结束遍历
        }
        next_mode = app_next_mode(next_mode);  // 该模式进不去，取模式表中的下一个模式继续尝试
        if (traverse_first == next_mode) {      //已经遍历了一轮没有可以进入的模式，则跳转到IDLE
            next_mode = app_get_mode_by_name(APP_MODE_IDLE);  // 所有模式都进不去时退到 IDLE，保证系统不会卡死
            g_mode_switch_arg = IDLE_MODE_WAIT_DEVONLINE;  // IDLE 子状态设为等待设备上线，有设备接入时再切出
            break;  // 不再继续遍历
        }
    } while (next_mode);  // 只要还有模式就继续遍历，遍历完一轮后会强制退到 IDLE

    //处理开了多个模式，但是除了当前模式其他模式都无法进入的情况，不要重复切换当前任务
    if (app_get_current_mode() && app_get_current_mode()->name == next_mode->name && curr_mode_exiting == false) {  // 最终目标仍是当前模式且当前模式没在退出，避免重复切换同一模式
        return NULL;  // 无需切换
    }

#if TCFG_MIX_RECORD_ENABLE  // 开启混合录音功能时才需要在切模式前停止录音
    //切换模式前关闭混合录音
    if (get_mix_recorder_status()) {  // 正在混合录音才需要停止
        mix_recorder_stop();  // 停止混合录音，避免切模式时录音资源冲突
    }
#endif // TCFG_MIX_RECORD_ENABLE

    /*
     * 等待当前模式退出
     */
    if (!app_try_exit_curr_mode()) {  // 当前模式还没退出完成(如还在关蓝牙)，本次先不切换
        putchar('T');  // 打印 T 表示触发了一次模式退出等待/重试，便于调试
        if (mode_retry_timer != 0xff) {  // 已经有一个重试定时器在跑，先删掉再重新计时
            sys_hi_timeout_del(mode_retry_timer);  // 删除旧的高精度定时器，避免重复投递切换消息
        }
        mode_retry_timer = sys_hi_timeout_add(NULL, retry_goto_mode_in_irq, 100);  // 100ms 后重试一次切换，给当前模式留出足够的退出时间
        curr_mode_exiting = true;  // 标记当前模式正在退出，允许同一模式稍后被重新进入
        return NULL;  // 本次不返回模式，主循环会继续等消息
    }

    curr_mode_exiting = false;  // 当前模式已退出完成，清掉退出标记

    return next_mode;  // 返回最终可以进入的模式
}

/**
 * @brief  获取一条应用消息，并完成按键映射与消息拦截处理
 * @param  msg 消息缓冲区(4 个 int)；max_num 缓冲区能容纳的消息个数；key_table 当前模式的按键映射表，可为 NULL
 * @return 1 表示消息有效可继续分发；0 表示消息已被拦截丢弃
 * @note   蓝牙模式下按键消息需要同步给对耳，但切模式按键只在本机生效
 */
int app_get_message(int *msg, int max_num, const struct key_remap_table *key_table)
{
    const struct app_msg_handler *handler;  // 遍历消息拦截回调时用的临时指针
    uint32_t rets_addr;  // 保存本函数的返回地址，用于调试时定位消息来源
    __asm__ volatile("%0 = rets ;" : "=r"(rets_addr));  // 内联汇编读取 rets 寄存器，得到调用本函数的返回地址

    app_core_get_message(msg, max_num);  // 阻塞等待一条应用层消息

    if (msg[1] == APP_MSG_MUSIC_PLAY_SUCCESS) {  // 专门跟踪音乐播放成功消息，用于排查播放异常问题
        printf("app_get_message  APP_MSG_MUSIC_PLAY_SUCCESS:0x%x\n", rets_addr);  // 打印返回地址，便于回溯是谁触发了这条消息
    }

    if (msg[0] == MSG_FROM_KEY && key_table) {  // 消息来自按键且当前模式有按键映射表时才做按键映射
        /*
         * 按键消息映射成当前模式的消息
         */
        struct app_mode *mode = app_get_current_mode();  // 取当前模式，不同模式的按键映射规则不同
        if (mode) {  // 取不到模式就不做映射，直接用原始消息
            int key_msg = app_key_event_remap(key_table, msg + 1);  // 按映射表把原始按键事件翻译成应用层消息
            if (key_msg == APP_MSG_NULL) {  // 映射结果为空说明该按键在本模式下无效
                return 1;  // 丢弃该按键消息，避免上层误处理
            }
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN))  // 仅在 LE Audio BIS 广播收发方案下才需要下面的处理
#if (LEA_BIG_CUSTOM_DATA_EN && LEA_BIG_VOL_SYNC_EN && (!TCFG_KBOX_1T3_MODE_EN))  // 开启 BIG 自定义数据音量同步且非 1T3 模式时才需要
            if ((get_broadcast_role() == BROADCAST_ROLE_RECEIVER) && get_receiver_connected_status()) {  // 本机是广播接收端且已连接，才屏蔽本地音量键
                if ((key_msg == APP_MSG_VOL_UP) || (key_msg == APP_MSG_VOL_DOWN)) {  // 音量由发送端通过自定义数据同步过来，本地音量键不再生效
                    return 1;  // 丢弃本地音量键消息，交由同步数据统一控制音量
                }
            }
#endif  // LEA_BIG 音量同步条件编译结束
#endif  // LE Audio BIS 条件编译结束
            if (mode->name == APP_MODE_BT) { //蓝牙模式 判断是否需要tws同步按键消息
#if (TCFG_USER_TWS_ENABLE && TCFG_APP_BT_EN)  // 开启 TWS 功能时，按键消息需要同步给对耳
                if (key_msg != APP_MSG_CHANGE_MODE) {  // 切模式消息不能同步给对耳，否则两台机器会同时切模式
                    bt_tws_key_msg_sync(key_msg);  // 把按键消息同步给对耳，保持双机状态一致
                } else {  // 切模式按键只在本机生效
                    msg[0] = MSG_FROM_APP;  // 把消息来源改成应用层内部消息
                    msg[1] = key_msg;  // 把消息内容换成映射后的按键消息
                }
#else  // 未开启 TWS 时按键只在本机处理
                msg[0] = MSG_FROM_APP;  // 消息来源改为应用层内部消息
                msg[1] = key_msg;  // 消息内容改为映射后的按键消息
#endif  // TWS 条件编译结束
            } else {  // 非蓝牙模式的按键只在本机处理
                if (msg[0] == MSG_FROM_RTC) {  // 来自 RTC(闹钟)的消息需要保留来源
                    msg[0] = MSG_FROM_RTC;  // 保持 RTC 来源不变，让上层能区分闹钟事件
                    msg[1] = key_msg;  // 消息内容改为映射后的按键消息
                } else {  // 其它来源统一转成应用层内部消息
                    msg[0] = MSG_FROM_APP;  // 消息来源改为应用层内部消息
                    msg[1] = key_msg;  // 消息内容改为映射后的按键消息
                }
            }
        }
    }

    //消息截获,返回1表示中断消息分发
    int abandon = 0;  // 是否丢弃本条消息的标志，由拦截回调决定
    for_each_app_msg_prob_handler(handler) {  // 遍历所有注册的消息拦截回调
        if (handler->from == msg[0]) {  // 只回调关心该消息来源的处理器
            abandon = handler->handler(msg + 1);  // 交给拦截回调处理，由它决定是否丢弃该消息
            if (abandon) {  // 已被拦截，无需再遍历后续回调
                break;  // 结束回调遍历
            }
        }
    }
    if (abandon) {  // 消息被拦截，不再向上层分发
        return 0;  // 返回 0 表示本条消息已被消费
    }
    return 1;  // 返回 1 表示消息有效，交给上层继续分发
}

/**
 * @brief  应用主任务循环：不断进入模式，模式运行结束后再进入下一个模式
 * @param  p 任务参数，未使用
 * @return 无(死循环，不返回)
 * @note   各模式的 enter 函数负责返回下一个模式，模式内部不要长期阻塞
 */
static void app_task_loop(void *p)
{
    struct app_mode *mode;  // 当前要运行的模式对象指针

    mode = app_task_init();  // 完成系统初始化并取得首个要进入的模式

    while (1) {  // 主循环：进入模式→模式运行结束返回新模式→再进入，永不退出
        app_set_current_mode(mode);  // 记录当前模式，供按键映射、消息分发等查询使用
        /*需要每个模式单独音量可以打开该接口，注意:应用流程不完善，需要完善流程每个模式单独记录音量，不然会导致音量混乱*/
#if TCFG_APP_DSP_EN  // 开启 DSP 模式时才有音效数字音量的默认值初始化
        audio_digital_vol_default_init();  // 每次进模式都恢复数字音量默认值，防止上一个模式残留
#endif  // TCFG_APP_DSP_EN 条件编译结束
//需要根据具体开发需求选择是否开启切mode也需要缓存flash
//1.需要注意的缓存到flash需要较长一段时间（1~3s），特别是从蓝牙后台模式切换到蓝牙前台模式，会出现用户明显感知卡顿现象，因此需要具体需求选择性开启。
#if 0  // 该段默认关闭：切模式存 flash 耗时 1~3s，会造成明显卡顿
        //如果开启了VM配置项暂存RAM功能则在每次切模式的时候保存数据到vm_flash,避免丢失数据
        if (get_vm_ram_storage_enable()) {  // VM 参数暂存在 RAM 时才需要落盘
            vm_flush2flash();  // 把 RAM 中的 VM 参数写回 flash，避免掉电丢失
        }
#endif //#if 0
//


#if (RCSP_MODE && RCSP_DEVICE_STATUS_ENABLE)  // 开启 RCSP 且需要上报设备状态时才通知手机 APP
        function_change_inform(mode->name, 0);  // 告知手机 APP 当前功能(模式)已经变化
#endif  // RCSP 设备状态条件编译结束


        switch (mode->name) {  // 按模式名分发到对应的模式运行函数
        case APP_MODE_IDLE:  // IDLE 模式：待机/充电/等待设备上线
            mode = app_enter_idle_mode(g_mode_switch_arg);  // 运行 IDLE 模式，返回下一个要进入的模式
            break;  // 跳出 switch
        case APP_MODE_POWERON:  // POWERON 模式：播开机音、等待上电稳定的过渡模式
            mode = app_enter_poweron_mode(g_mode_switch_arg);  // 运行开机模式，返回下一个要进入的模式
            break;  // 跳出 switch
#if TCFG_APP_BT_EN  // 开启蓝牙模式时才编译该分支
        case APP_MODE_BT:  // 蓝牙模式：A2DP 音乐与 HFP 通话
            mode = app_enter_bt_mode(g_mode_switch_arg);  // 运行蓝牙模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_BT_EN 条件编译结束

#if TCFG_APP_MUSIC_EN  // 开启音乐模式(播放 SD/U 盘文件)时才编译该分支
        case APP_MODE_MUSIC:  // 音乐模式：播放本地存储中的音频文件
            mode = app_enter_music_mode(g_mode_switch_arg);  // 运行音乐模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_MUSIC_EN 条件编译结束

#if TCFG_APP_FM_EN  // 开启 FM 收音模式时才编译该分支
        case APP_MODE_FM:  // FM 模式：收音机功能
            mode = app_enter_fm_mode(g_mode_switch_arg);  // 运行 FM 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_FM_EN 条件编译结束

#if TCFG_APP_RECORD_EN  // 开启录音模式时才编译该分支
        case APP_MODE_RECORD:  // 录音模式：把 MIC 声音录到存储介质
            mode = app_enter_record_mode(g_mode_switch_arg);  // 运行录音模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_RECORD_EN 条件编译结束

#if TCFG_APP_LINEIN_EN  // 开启 LINEIN 输入模式时才编译该分支
        case APP_MODE_LINEIN:  // LINEIN 模式：播放外部模拟音频输入
            mode = app_enter_linein_mode(g_mode_switch_arg);  // 运行 LINEIN 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_LINEIN_EN 条件编译结束

#if TCFG_APP_RTC_EN  // 开启 RTC 模式时才编译该分支
        case APP_MODE_RTC:  // RTC 模式：闹钟响铃与时钟显示
            mode = app_enter_rtc_mode(g_mode_switch_arg);  // 运行 RTC 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_RTC_EN 条件编译结束
#if TCFG_APP_PC_EN  // 开启 PC(USB)模式时才编译该分支
        case APP_MODE_PC:  // PC 模式：USB 声卡/U 盘
            mode = app_enter_pc_mode(g_mode_switch_arg);  // 运行 PC 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_PC_EN 条件编译结束

#if TCFG_APP_SPDIF_EN  // 开启 SPDIF 输入模式时才编译该分支
        case APP_MODE_SPDIF:  // SPDIF 模式：播放外部数字音频输入
            mode = app_enter_spdif_mode(g_mode_switch_arg);  // 运行 SPDIF 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_SPDIF_EN 条件编译结束
        case APP_MODE_UPDATE:  // 升级模式：受消息控制，不额外加开关宏
            mode = app_enter_update_mode(g_mode_switch_arg);  // 运行升级模式，返回下一个要进入的模式
            break;  // 跳出 switch
#if TCFG_APP_IIS_EN  // 开启 IIS(I2S)模式时才编译该分支
        case APP_MODE_IIS:  // IIS 模式：播放外部 I2S 数字音频输入
            mode = app_enter_iis_mode(g_mode_switch_arg);  // 运行 IIS 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_IIS_EN 条件编译结束


#if TCFG_APP_MIC_EN  // 开启 MIC(扩音)模式时才编译该分支
        case APP_MODE_MIC:  // MIC 模式：麦克风实时扩音
            mode = app_enter_mic_mode(g_mode_switch_arg);  // 运行 MIC 模式，返回下一个要进入的模式
            break;  // 跳出 switch
#endif  // TCFG_APP_MIC_EN 条件编译结束

#if TCFG_APP_SURROUND_SOUND_EN && LEA_DUAL_STREAM_MERGE_TRANS_MODE  // 开启环绕声且为 LE Audio 双流合并传输方案时才编译该分支
        case APP_MODE_SURROUND_SOUND:  // 环绕声模式：多机组合形成环绕声场
#if ((SURROUND_SOUND_FIX_ROLE_EN == 1 && SURROUND_SOUND_ROLE != 0))  // 固定角色且本机是接收端时才允许进入该模式
            //环绕声项目，固定角色并且是接收端，才能进入SURROUND_SOUND模式
            y_printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>> Enter Surround Sound mode!\n");  // 打印进入环绕声模式的提示，方便调试组网过程
            mode = app_enter_surround_sound_mode(g_mode_switch_arg);  // 运行环绕声模式，返回下一个要进入的模式
#elif (SURROUND_SOUND_FIX_ROLE_EN == 0)  // 角色不固定时，需要在运行时判断本机是否接收端
            //环绕声项目，非固定角色，要判断是不是接收端，才能进SURROUND_SOUND模式做接收
            u8 role = get_surround_sound_role();  // 读取本机当前的环绕声角色
            if (role > 0 && role < SURROUND_SOUND_ROLE_MAX) {  // 角色已设定且合法(排除未设定与越界值)才允许进入
                y_printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>> Enter Surround Sound mode!\n");  // 打印进入环绕声模式的提示
                mode = app_enter_surround_sound_mode(g_mode_switch_arg);  // 运行环绕声模式，返回下一个要进入的模式
            }
#endif  // SURROUND_SOUND_FIX_ROLE_EN 条件编译结束
#endif  // 环绕声模式条件编译结束
            break;  // 无论是否真正进入环绕声模式都要跳出 switch

        case APP_MODE_SINK:  // SINK 模式：本地 TWS 从机
#if TCFG_LOCAL_TWS_ENABLE  // 开启本地 TWS 功能时才允许进入 SINK 模式
            mode = app_enter_sink_mode(g_mode_switch_arg);  // 运行 SINK 模式，返回下一个要进入的模式
#endif  // TCFG_LOCAL_TWS_ENABLE 条件编译结束
            break;  // 跳出 switch

#if TCFG_APP_LOUDSPEAKER_EN  // 开启扩音器模式时才编译该分支
        case APP_MODE_LOUDSPEAKER:  // 扩音器模式：大功率扩音输出
            mode = app_enter_loudspeaker_mode(g_mode_switch_arg);  // 运行扩音器模式，返回下一个要进入的模式
            break;  // 跳出 switch

#endif  // TCFG_APP_LOUDSPEAKER_EN 条件编译结束
#if TCFG_APP_DSP_EN  // 开启 DSP 模式时才编译该分支
        case APP_MODE_DSP:  // DSP 模式：纯音效处理，无蓝牙/BT 通路
            mode = app_enter_dsp_mode(g_mode_switch_arg);  // 运行 DSP 模式，返回下一个要进入的模式
            break;  // 跳出 switch

#endif  // TCFG_APP_DSP_EN 条件编译结束
        default:  // 未知模式时的兜底分支
            break;  // 直接跳出，本轮不进入任何模式
        }
    }

}

/**
 * @brief  应用入口，创建 app_core 任务并启动操作系统
 * @param  无
 * @return 无
 * @note   os_start() 不会返回，其后的 while 只是编译兜底
 */
void app_main()
{
    task_create(app_task_loop, NULL, "app_core");  // 创建应用主任务：入口 app_task_loop，任务名必须与任务表中的 app_core 一致

    // 启动操作系统开始任务调度，该函数不会返回，后面的 while 只是编译兜底
    os_start(); //no return
    while (1) {  // 正常情况下执行不到这里，仅作兜底防止跑飞
        asm("idle");  // 汇编空转指令，让 CPU 进入 idle 省电状态
    }
}

