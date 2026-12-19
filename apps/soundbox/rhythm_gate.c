/*******************************************************************************
 * 文件名称：rhythm_gate.c
 * 功能描述：节奏门控——判断当前声音"是不是成节奏的音乐"
 * 设计说明：
 *   1. 这是"商品货"逻辑的核心：能量层(FFT/通量)只能回答"有没有响"，回答不了
 *      "是不是音乐"。空调风噪、说话、拍桌、关门在能量层看都可能够响，所以必须
 *      再叠一层"时间层面"的判定——节拍间隔(IOI)是否稳定、是否落在合理区间。
 *   2. 四道闸门，任一不通过都不算一拍：
 *      ①稳态底噪门：能量必须超过底噪的 K 倍（默认2.5倍），挡空调/风噪/发动机；
 *      ②幅度迟滞：触发一次后必须等能量回落到门限内才允许下一次，挡持续音量；
 *      ③间隔一致性：最近若干节拍间隔必须落在 250~1000ms 且波动≤55%，
 *        说话(音节间隔常<250ms且乱)、拍桌/关门(只有孤立几拍)都攒不出来；
 *      ④音乐停止判定：连续 6 秒攒不出稳定间隔就退出律动，回柔和呼吸。
 *   3. 本模块不参与 FFT 与通量计算，入场判断(onset)由 beat_led.c 给出。
 * 注意事项：
 *   - 所有状态只在灯效任务上下文访问，无需加锁；
 *   - 全部整数定点，无浮点；
 *   - now_ms 由调用方累加传入，必须单调递增，允许 u32 回绕。
 ******************************************************************************/

#include "system/includes.h"                  // 基础类型与 printf
#include "app_config.h"                       // TCFG_RHYTHM_* / TCFG_NOISE_FLOOR_* 配置宏
#include "rhythm_gate.h"                      // 本模块对外接口

#if TCFG_BEAT_LED_ENABLE

#define GATE_FRAME_MS  64                     // 本模块调用间隔(ms)：256点@4kHz≈64ms一帧FFT，节奏消失计时按此累加

/* ---------------- 模块内部状态（只在灯效任务上下文访问） ---------------- */
static u32 g_noise_floor;                     // 稳态底噪：低中频能量的慢速跟踪值，代表当前环境的"背景电平"
static u8  g_noise_inited;                    // 底噪是否已用首帧初始化，避免从0慢慢爬升导致开机误触发
static u32 g_nf_frac;                         // 底噪上爬的小数累积：差值<64时右移会被截断成0，靠累积保证能慢慢收敛到真实环境电平
static u32 g_env_lm;                          // 低中频能量平滑值(约0.5秒)：抗单帧尖峰，用于判断"音乐是否还在响"
static u8  g_armed = 1;                       // 幅度迟滞：1=允许触发下一拍，0=必须等能量回落才重新允许
static u32 g_last_hit_lm;                     // 上一次通过幅度门时的能量，迟滞恢复以它为参考
static u32 g_last_hit_ms;                     // 上一次通过幅度门时的时刻(ms)，用于迟滞兜底恢复
static u16 g_ioi[TCFG_RHYTHM_WIN];            // 最近若干个节拍间隔(ms)的环形缓冲
static u8  g_ioi_idx;                         // 环形缓冲写指针
static u8  g_ioi_cnt;                         // 缓冲内有效间隔数量，最大等于 TCFG_RHYTHM_WIN
static u8  g_ioi_miss;                        // 连续超界的间隔次数：单次超界(换气/间奏)不清空，连续2次才清
static u32 g_last_onset_ms;                   // 上一次有效节拍的时刻(ms)
static u32 g_last_valid_ioi_ms;               // 上一次记录到合法节拍间隔(230~1000ms)的时刻(ms)，用于退出判定
static u8  g_onset_seen;                      // 是否收到过至少一次节拍：区分"首个节拍"与"后续节拍"
static u8  g_active;                          // 1=当前判定为成节奏的音乐，允许律动
static u32 g_dbg_cnt;                         // 联调打印计数，每32次(约2秒)输出一行内部状态
static u32 g_stale_ms;                        // 律动期间"连续攒不出节奏"的时长(ms)：连续超时即判定音乐已停
static u32 g_voice_bad_ms;                    // 律动期间"连续像说话"的时长(ms)：voice/lowmid 持续超阈值即强制退出
static u32 g_no_rhythm_ms;                    // 律动期间"节拍间隔持续不稳定"的时长(ms)：连续超时判定不是音乐(敲桌/杂音等)
static u32 g_low_bad_ms;                      // 律动期间"连续像说话(低频独占)"的时长(ms)：音乐停后大声说话退不掉能量判据时由它兜底
static u8  g_speech_win[TCFG_RHYTHM_SPEECH_WIN]; // 人声占比滑窗：0=正常 1=人声高频占优(voice>lowmid) 2=低频独占(voice<lowmid×55%)，两类都判为说话特征
static u8  g_speech_idx;                      // 人声占比滑窗环形写指针
static u8  g_speech_cnt;                      // 人声占比滑窗已填充数量(饱和在WIN)

/**
 * @brief  清空节拍间隔缓冲
 * @param  无
 * @return 无
 * @note   间隔超界或退出律动时调用，让下一次判定从头攒拍
 */
static void ioi_clear(void)
{
    g_ioi_idx = 0;                            // 写指针归零
    g_ioi_cnt = 0;                            // 有效数量清零
    g_ioi_miss = 0;                           // 连续超界计数一起清零
}

/**
 * @brief  判断已记录的节拍间隔是否"稳定到可以认为是音乐"
 * @param  无
 * @return 1=稳定，0=不稳定或间隔数量不够
 * @note   判据：最大间隔与最小间隔的相对差 ≤ TCFG_RHYTHM_JITTER_X100 %
 *         音乐的鼓点间隔基本恒定，所以差值小；说话/拍桌的间隔忽长忽短，差值大
 * @note   漏检容忍：以最小间隔为基准，把接近基准2/3倍的间隔折算回1拍再算波动。
 *         真实音乐漏检1拍时间隔变成2倍(如330→660ms)，折算回330ms后波动立刻收敛；
 *         说话的间隔是无规律的，不会成整数倍，折算无效，仍会被波动门挡掉。
 */
static u8 rhythm_is_stable(void)
{
    if (g_ioi_cnt < TCFG_RHYTHM_MIN_CNT) {    // 间隔数量不足，直接判不稳定
        return 0;
    }
    u8 start = (u8)((g_ioi_idx + TCFG_RHYTHM_WIN - TCFG_RHYTHM_MIN_CNT) % TCFG_RHYTHM_WIN); // 最近MIN_CNT个的起点

    /* 第一遍：找最小间隔作为基准节拍 */
    u16 mn = 0xFFFF;
    for (u8 i = 0; i < TCFG_RHYTHM_MIN_CNT; i++) {
        u16 v = g_ioi[(start + i) % TCFG_RHYTHM_WIN];
        if (v < mn) {
            mn = v;
        }
    }
    if (mn == 0) {                            // 防除零
        return 0;
    }

    /* 第二遍：把接近基准整数倍的间隔折算回1拍，再求折算后的最小/最大 */
    u16 fmn = 0xFFFF;                         // 折算后的最小间隔
    u16 fmx = 0;                              // 折算后的最大间隔
    for (u8 i = 0; i < TCFG_RHYTHM_MIN_CNT; i++) {
        u16 v = g_ioi[(start + i) % TCFG_RHYTHM_WIN];
        u16 folded = v;                       // 默认不折算
#if TCFG_RHYTHM_FOLD_EN
        for (u8 k = 2; k <= TCFG_RHYTHM_FOLD_MAX; k++) { // 尝试2倍、3倍...折算
            u32 expect = (u32)mn * k;         // 基准的k倍期望值
            /* v 落在 [expect×(1-tol), expect×(1+tol)] 内才折算 */
            if ((u32)v * 100 >= expect * (100 - TCFG_RHYTHM_FOLD_TOL_X100) &&
                (u32)v * 100 <= expect * (100 + TCFG_RHYTHM_FOLD_TOL_X100)) {
                u16 f = v / k;                // 折算回1拍
                if (f >= TCFG_RHYTHM_MIN_MS) { // 折算后不能快于节拍下限，否则折算无效
                    folded = f;
                }
                break;                        // 找到匹配的倍数就停止
            }
        }
#endif
        if (folded < fmn) {                   // 更新折算后的最小值
            fmn = folded;
        }
        if (folded > fmx) {                   // 更新折算后的最大值
            fmx = folded;
        }
    }

    if (fmx == 0) {                           // 防除零
        return 0;
    }
    return ((u32)(fmx - fmn) * 100 <= (u32)fmx * TCFG_RHYTHM_JITTER_X100) ? 1 : 0; // 折算后波动在容限内算稳定
}

/**
 * @brief  稳态底噪跟踪：快下跟、慢上爬，且"只跟随低能量段"
 * @param  lowmid 当前低中频能量
 * @return 无
 * @note   关键：上爬只在"能量仍然看起来像噪声"时允许（lowmid < 底噪×2）。
 *         一旦能量明显高于底噪两倍（说明在放音乐/说话），底噪直接冻结，
 *         否则底噪会被音乐一路抬上去，门限越抬越高，最后把音乐自己挡在门外。
 *         这是上一版"全程不律动"的根因：每帧强制+1让底噪1秒就追上了音乐。
 */
static void noise_update(u32 lowmid)
{
    if (!g_noise_inited) {                    // 首帧直接以当前能量为起点
        g_noise_floor = lowmid ? lowmid : 1;  // 至少为1，避免门限宽度为0
        g_nf_frac = 0;                        // 小数累积清零
        g_noise_inited = 1;                   // 标记已初始化
        return;
    }
    if (lowmid < g_noise_floor) {             // 能量低于底噪：快速下跟
        u32 d = (g_noise_floor - lowmid) >> TCFG_NOISE_FLOOR_DOWN_SHIFT; // 每帧走差距的1/2
        if (d == 0) {                         // 整数移位被截断成0会导致底噪卡死不动
            d = 1;                            // 至少走1格，保证底噪始终能跟下来
        }
        g_noise_floor = (g_noise_floor > d) ? (g_noise_floor - d) : 1;   // 递减，最低保持1
        g_nf_frac = 0;                        // 下跟时清掉上爬的小数累积
    } else if (lowmid > g_noise_floor) {      // 能量高于底噪：只在空闲时慢速上爬
        if (g_active) {                       // 律动期间冻结上爬，避免音乐/环境声把底噪抬高
            return;
        }
        if (lowmid * 10 < g_noise_floor * 20) { // 只有能量还在底噪2倍以内，才认为"仍是噪声"
            /* 差值小于64时 (diff>>6)==0 永远不涨（实测 fl 卡在26，真实环境45），
             * 改用小数累积：每帧把差值累进 g_nf_frac，攒够64才给底噪+1，收敛速度不变但不会卡死 */
            g_nf_frac += (lowmid - g_noise_floor);
            u32 add = g_nf_frac >> TCFG_NOISE_FLOOR_UP_SHIFT;
            if (add > 0) {
                g_noise_floor += add;         // 缓慢上升，慢慢贴合环境噪声
                g_nf_frac -= add << TCFG_NOISE_FLOOR_UP_SHIFT;
            }
        }
    }
    /* 能量超过底噪2倍：判定有声音进来，底噪冻结不动，避免被音乐抬高 */
}

/**
 * @brief  节奏门控主处理：每帧调用一次，决定本帧是否允许灯带闪一下
 * @param  now_ms 当前毫秒时基，由调用方累加传入
 * @param  lowmid 当前鼓点带能量(b0+b1，16~250Hz)
 * @param  onset  1=能量层判定为一次节拍候选
 * @return 1=本帧允许闪，0=不允许
 * @note   调用频率约15.6次/秒（跟随FFT帧率），因此250ms对应约4帧、1000ms对应约16帧
 */
u8 rhythm_gate_process(u32 now_ms, u32 lowmid, u32 voice, u8 onset, u8 sustain_ok)
{
    noise_update(lowmid);                                         // 闸门①：先更新稳态底噪
    g_env_lm = (g_env_lm * (TCFG_RHYTHM_ENV_WIN - 1) + lowmid) / TCFG_RHYTHM_ENV_WIN; // 0.5秒平滑能量，抗单帧尖峰
    /* 幅度门：入场用底噪×2.5挡环境声；律动中降到×1.5，否则音乐变轻的乐句(kick 94~136 < 130)被挡光，
     * 4.5秒收不到合法间隔会误判 no rhythm 退出(日志 03:41.234 实测) */
    u32 gate = g_noise_floor * (g_active ? TCFG_RHYTHM_ACTIVE_GATE_K_X10 : TCFG_NOISE_FLOOR_K_X10);

    /* 人声占比滑窗：统计最近1秒的说话特征帧占比，入场时用来否决说话。
     *   特征1(高频占优)：voice(b2+b3) > lowmid(b1+b2)，共振峰在250~1kHz的说话，音乐实测~32%；
     *   特征2(低频独占)：voice < lowmid×55%，低沉男声F0落在125-250Hz、500Hz以上几乎没能量(日志mxsgfjt1实测sp=0却仍是说话)。 */
    u8 frame_cls = 0;                                             // 本帧分类：0=正常 1=高频占优 2=低频独占
    if (lowmid > 0) {
        if (voice > lowmid) {
            frame_cls = 1;
        } else if (voice * 100 < lowmid * TCFG_RHYTHM_SPEECH_LOW_X100) {
            frame_cls = 2;
        }
    }
    g_speech_win[g_speech_idx] = frame_cls;                       // 写入滑窗
    if (++g_speech_idx >= TCFG_RHYTHM_SPEECH_WIN) {               // 环形指针前移
        g_speech_idx = 0;
    }
    if (g_speech_cnt < TCFG_RHYTHM_SPEECH_WIN) {                  // 已填充数量递增，饱和在WIN
        g_speech_cnt++;
    }
    u8 speech_frames = 0;                                         // 窗口内高频占优帧数
    u8 low_frames = 0;                                            // 窗口内低频独占帧数
    for (u8 i = 0; i < g_speech_cnt; i++) {
        if (g_speech_win[i] == 1) {
            speech_frames++;
        } else if (g_speech_win[i] == 2) {
            low_frames++;
        }
    }
    u8 speech_ratio = g_speech_cnt ? (u8)(speech_frames * 100 / g_speech_cnt) : 0; // 高频占优占比(%)
    u8 low_ratio = g_speech_cnt ? (u8)(low_frames * 100 / g_speech_cnt) : 0;       // 低频独占占比(%)

    /* 联调打印：约每2秒输出一次门控内部状态，一眼看出卡在哪一层（验证通过后随采集开关一起关掉） */
    if (++g_dbg_cnt >= 32) {                                      // 15.6次/秒 × 32 ≈ 2秒
        g_dbg_cnt = 0;
        printf("[rhythm] lm=%d env=%d fl=%d gate=%d arm=%d cnt=%d act=%d sus=%d sp=%d sl=%d vbm=%d lb=%d nr=%d\n",
               (int)lowmid, (int)g_env_lm, (int)g_noise_floor, (int)gate,
               (int)g_armed, (int)g_ioi_cnt, (int)g_active,
               (int)sustain_ok, (int)speech_ratio, (int)low_ratio, (int)g_voice_bad_ms,
               (int)g_low_bad_ms, (int)g_no_rhythm_ms);
    }

    /* 闸门②：幅度迟滞的"重新武装"——能量回落到上次触发值的70%以下才允许下一次触发。
     * 注意这里不能用"底噪×K"作恢复条件：音乐一直在响时能量很少掉到那个水平，会导致只闪一下之后卡死。
     * 用相对上一次触发值回落，才符合真实鼓点"冲上去→掉下来"的波形。
     * 兜底：真实音乐里 125~500Hz 能量起伏只有 2~3 倍，谷值常常正好落在峰值的 70%~80% 之间，
     * 只靠相对值会永久卡在未武装（实测 lm=254 命中后要求回落到178以下，而谷值只有184~238，
     * 随后 5 秒一次都没再命中）。因此距上次命中超过 TCFG_RHYTHM_REARM_MS 强制重新武装。 */
    if (!g_armed) {                                               // 处于未武装状态
        if (lowmid * 100 <= g_last_hit_lm * TCFG_RHYTHM_REARM_X100) { // 已回落到上次触发的70%
            g_armed = 1;                                          // 重新允许触发
        } else if ((u32)(now_ms - g_last_hit_ms) >= TCFG_RHYTHM_REARM_MS) { // 超时兜底：保证不死锁
            g_armed = 1;                                          // 无条件重新武装
        }
    }

    /* 闸门④：音乐停止判定——两条互补判据，任一连续 4 秒不满足即退出：
     *   ①能量：0.5秒平滑能量 env ≤ 底噪×1.8 连续 4 秒 → 安静/只剩环境底噪，退出 "no music"；
     *   ②节奏：连续 4 秒没收到合法节拍间隔(230~1000ms)，或间隔持续不稳定 → 退出 "no rhythm"。
     * 为什么这样能同时解决"播放中不误退"和"停后说话/噪音也能退"：
     *   - 音乐播放中：有轻乐句，env 会掉但不会低于底噪×1.8(115 vs 104)；节奏上轻乐句里仍有
     *     合法间隔(间隔<230ms的连发假拍已忽略，不再清缓冲)，节奏稳定 → 两条都不触发，不误退；
     *   - 音乐停后安静：env 回到底噪 → ①退出；
     *   - 音乐停后说话/噪音：能量可能不低(①不触发)，但说话/噪音的节拍间隔要么没有(voice_reject)、
     *     要么<230ms被忽略、要么忽长忽短不稳定 → ②在 4 秒内退出，不用等安静；
     *   - 音乐停后电视/另一首有节奏的音乐：节奏稳定，会被当成音乐(合理)。 */
    u8 exit_reason = 0;                                           // 0=无音乐能量 1=说话特征 2=节奏不稳
    if (g_active) {
        if (g_env_lm * 10 > g_noise_floor * TCFG_RHYTHM_STALE_K_X10) {
            g_stale_ms = 0;                                       // 平滑能量仍高于底噪 → 音乐还在
        } else {
            g_stale_ms += GATE_FRAME_MS;                          // 低于门限 → 累加超时
            if (g_stale_ms >= TCFG_RHYTHM_STALE_MS) {             // 连续 4 秒无音乐能量 → 退出
                exit_reason = 0;
                goto do_exit;
            }
        }
#if TCFG_RHYTHM_VOICE_VET_EN
        /* 判据②：说话特征——voice 能量占优持续 3 秒。
         * 用漏积分而不是"一帧不是说话就清零"：大嗓门说话中间偶发一帧 voice<=lowmid
         * 会把 3 秒累计全清掉导致永远攒不满；改成每帧回落半帧，短时波动不影响累计。 */
        if ((lowmid > 0) && (voice * 100 > lowmid * TCFG_BEAT_VOICE_KICK_RATIO_X100)) {
            if (g_voice_bad_ms < TCFG_RHYTHM_VOICE_VET_MS) {
                g_voice_bad_ms += GATE_FRAME_MS;
            }
            if (g_voice_bad_ms >= TCFG_RHYTHM_VOICE_VET_MS) {
                exit_reason = 1;
                goto do_exit;                                     // 强制退出
            }
        } else if (g_voice_bad_ms > GATE_FRAME_MS / 2) {
            g_voice_bad_ms -= GATE_FRAME_MS / 2;                  // 漏积分：慢慢回落，不一次清零
        } else {
            g_voice_bad_ms = 0;
        }
#endif
#if TCFG_RHYTHM_SPEECH_EXIT_EN
        /* 判据③：低频独占说话——最近1秒低频独占帧占比≥75% 持续4秒 → 判为说话，退出。
         * 解决"音乐停后大声说话 env 一直高于底噪、节奏又碰巧成稳定间隔"导致退不掉(日志mxsm12u8
         * 04:40停后 sl=75~100 持续了25秒才退)。用漏积分，说话中间夹一声别的响不会清零。 */
        if ((g_speech_cnt >= TCFG_RHYTHM_SPEECH_WIN) &&
            (low_ratio >= TCFG_RHYTHM_SPEECH_LOW_RATIO_X100)) {
            if (g_low_bad_ms < 60000) {
                g_low_bad_ms += GATE_FRAME_MS;                    // 像说话 → 累加
            }
            if (g_low_bad_ms >= TCFG_RHYTHM_SPEECH_EXIT_MS) {
                exit_reason = 1;
                goto do_exit;                                     // 连续4秒像说话 → 退出
            }
        } else if (g_low_bad_ms > GATE_FRAME_MS / 2) {
            g_low_bad_ms -= GATE_FRAME_MS / 2;                    // 漏积分：慢慢回落，不一次清零
        } else {
            g_low_bad_ms = 0;
        }
#endif
#if TCFG_RHYTHM_NO_RHYTHM_EXIT_EN
        /* 判据②：节奏性校验——连续 4 秒没有合法节拍间隔，或间隔持续不稳定 → 不是音乐 */
        if ((u32)(now_ms - g_last_valid_ioi_ms) >= TCFG_RHYTHM_NO_RHYTHM_MS) {
            exit_reason = 2;                                      // 4秒没收到合法间隔(无节拍/全被忽略)
            goto do_exit;
        }
        if (g_ioi_cnt >= TCFG_RHYTHM_MIN_CNT && rhythm_is_stable()) {
            g_no_rhythm_ms = 0;                                   // 节奏仍然稳定 → 是音乐
        } else {
            g_no_rhythm_ms += GATE_FRAME_MS;                      // 节奏不稳 → 累加
            if (g_no_rhythm_ms >= TCFG_RHYTHM_NO_RHYTHM_MS) {
                exit_reason = 2;
                goto do_exit;                                     // 连续 4 秒节奏不稳 → 不是音乐
            }
        }
#endif
    } else {
        g_stale_ms = 0;
#if TCFG_RHYTHM_VOICE_VET_EN
        g_voice_bad_ms = 0;
#endif
#if TCFG_RHYTHM_SPEECH_EXIT_EN
        g_low_bad_ms = 0;
#endif
#if TCFG_RHYTHM_NO_RHYTHM_EXIT_EN
        g_no_rhythm_ms = 0;
#endif
    }
    goto post_stale_exit;

do_exit:
    g_active = 0;
    g_armed = 1;
    ioi_clear();
    g_onset_seen = 0;
    g_stale_ms = 0;
    g_voice_bad_ms = 0;
    g_low_bad_ms = 0;
    g_no_rhythm_ms = 0;
    printf("[rhythm] off, %s\n",
           (exit_reason == 1) ? "voice bad" : ((exit_reason == 2) ? "no rhythm" : "no music"));

post_stale_exit:
    ;

    if (!onset) {                                                 // 本帧没有节拍候选
        return 0;                                                 // 无拍可闪
    }
    if (!g_armed) {                                               // 迟滞未恢复，这一拍作废
        return 0;
    }
    if (lowmid * 10 <= gate) {                                    // 闸门①失败：能量盖不过底噪
        return 0;
    }
    g_armed = 0;                                                  // 通过幅度门，清迟滞等待回落
    g_last_hit_lm = lowmid;                                       // 记录本次触发能量，作为迟滞恢复的参考基准
    g_last_hit_ms = now_ms;                                       // 记录本次触发时刻，供迟滞超时兜底使用

    /* 闸门③：节拍间隔统计 */
    if (g_onset_seen) {                                           // 已有上一次节拍，可以算间隔
        u32 ioi = now_ms - g_last_onset_ms;                       // 本次与上次的间隔(ms)
        if (ioi < TCFG_RHYTHM_MIN_MS) {
            /* 过短间隔(<230ms)：判为重复触发/杂波，忽略本次，不更新基准时刻也不污染缓冲；
             * 音乐轻乐句里常有 70~170ms 的连发假拍，之前按"超界"处理会连续清缓冲导致误判不稳 */
        } else {
            /* 律动中间隔上限放宽到2000ms(入场仍1000ms)：间奏拍点稀疏时(实测770~1798ms)按1000判超界
             * 会连续miss清缓冲，4.5秒收不到合法间隔就误判 no rhythm 退出(日志mxsll3r4 22:24.492) */
            u32 ioi_max = g_active ? TCFG_RHYTHM_ACTIVE_MAX_MS : TCFG_RHYTHM_MAX_MS;
            if (ioi <= ioi_max) {                                 // 间隔落在合理节拍区间
                g_ioi_miss = 0;                                   // 来了一个正常节拍，连续超界计数清零
                g_ioi[g_ioi_idx] = (u16)ioi;                      // 记录间隔
                if (++g_ioi_idx >= TCFG_RHYTHM_WIN) {              // 环形指针前移
                    g_ioi_idx = 0;
                }
                if (g_ioi_cnt < TCFG_RHYTHM_WIN) {                 // 有效数量饱和在WIN，防止越界统计
                    g_ioi_cnt++;
                }
                g_last_valid_ioi_ms = now_ms;                     // 记录最近一次合法间隔时刻(退出判定用)
            } else if (++g_ioi_miss >= TCFG_RHYTHM_IOI_MISS_MAX) { // 连续超界达宏定义次数才清缓冲（默认3）
                ioi_clear();                                      // 音乐有换气/间奏，单次空档不该把前面攒的全清掉
            }
            g_last_onset_ms = now_ms;                             // 只有合法间隔才更新基准时刻
        }
    } else {
        g_last_onset_ms = now_ms;                                 // 首个节拍只记时刻
        g_onset_seen = 1;                                         // 标记已收到过节拍
    }

    if (!g_active) {                                              // 尚未进入律动，判断能否开启
        /* 入场人声否决：最近1秒高频占优占比≥70% 或 低频独占占比≥75% → 判为说话，不让进入；
         * 只在入场检查，律动中不检查(避免带人声音乐被误退)；不影响入场速度(同帧判断)。 */
        u8 speech_block = (g_speech_cnt >= TCFG_RHYTHM_SPEECH_WIN) &&
                          ((speech_ratio >= TCFG_RHYTHM_SPEECH_VOICE_X100) ||
                           (low_ratio >= TCFG_RHYTHM_SPEECH_LOW_RATIO_X100));
        if (speech_block) {
            /* 说话：不进入律动，但不清间隔缓冲(等真正音乐来了继续攒) */
        } else if (g_ioi_cnt >= TCFG_RHYTHM_MIN_CNT && rhythm_is_stable()) { // 攒够间隔且波动够小
            g_active = 1;                                         // 判定为音乐，开启律动
            g_last_valid_ioi_ms = now_ms;                         // 退出判定计时从进入时刻起算
            g_no_rhythm_ms = 0;                                   // 节奏不稳计时清零
            printf("[rhythm] on, cnt=%d ioi=%dms\n", (int)g_ioi_cnt,
                   (int)g_ioi[(g_ioi_idx + TCFG_RHYTHM_WIN - 1) % TCFG_RHYTHM_WIN]); // 取刚写入的那个间隔
        } else if (g_ioi_cnt >= TCFG_RHYTHM_MIN_CNT) {             // 数量够了但波动超容限：打出来看差多少
            u8 s = (u8)((g_ioi_idx + TCFG_RHYTHM_WIN - TCFG_RHYTHM_MIN_CNT) % TCFG_RHYTHM_WIN); // 最近MIN_CNT个的起点
            printf("[rhythm] unstable cnt=%d ioi=", (int)g_ioi_cnt); // 打印统计到的最近几个间隔(ms)
            for (u8 i = 0; i < TCFG_RHYTHM_MIN_CNT; i++) {         // 按时间顺序输出，方便算波动
                u8 k = (u8)((s + i) % TCFG_RHYTHM_WIN);            // 环形索引
                printf("%d%s", (int)g_ioi[k], (i + 1 == TCFG_RHYTHM_MIN_CNT) ? "\n" : ",");
            }
        }
    }

    return g_active ? 1 : 0;                                      // 只有已进入律动才允许闪
}

/**
 * @brief  查询当前是否处于律动状态
 * @param  无
 * @return 1=有稳定节奏（灯效走律动），0=无节奏（灯效走柔和呼吸）
 * @note   供 scene_manager 决定走哪个渲染分支
 */
u8 rhythm_gate_is_active(void)
{
    return g_active;
}

/**
 * @brief  读取当前稳态底噪
 * @param  无
 * @return 低中频底噪幅度(与传入的 lowmid 同量纲)
 * @note   供 beat_led.c 判断"本帧是否为响帧"，用于音乐持续性判据：
 *         能量显著高于底噪的帧占比高，说明是持续的音乐，而不是孤立冲击或断续说话。
 */
u32 rhythm_gate_get_noise_floor(void)
{
    return g_noise_floor;
}

/**
 * @brief  节奏门控初始化
 * @param  无
 * @return 无
 * @note   在灯效任务启动、上电动画之前调用一次
 */
void rhythm_gate_init(void)
{
    g_noise_floor   = 0;                      // 底噪清零，等首帧初始化
    g_noise_inited  = 0;                      // 未初始化标志
    g_armed         = 1;                      // 上电允许第一次触发
    g_last_hit_lm   = 0;                      // 无历史触发
    g_last_onset_ms = 0;                      // 无历史节拍
    g_last_valid_ioi_ms = 0;                  // 无历史合法间隔
    g_onset_seen    = 0;                      // 首个节拍尚未到达
    g_active        = 0;                      // 初始不律动，先走柔和呼吸
    g_stale_ms      = 0;                      // 节奏消失计时清零
    g_voice_bad_ms  = 0;                      // 说话特征计时清零
    g_low_bad_ms    = 0;                      // 低频独占说话计时清零
    g_no_rhythm_ms  = 0;                      // 节奏不稳计时清零
    g_env_lm        = 0;                      // 平滑能量清零，随后每帧跟随实际能量收敛
    g_nf_frac       = 0;                      // 底噪上爬小数累积清零
    g_speech_idx    = 0;                      // 人声占比滑窗写指针归零
    g_speech_cnt    = 0;                      // 人声占比滑窗已填充数量归零
    ioi_clear();                              // 间隔缓冲清零
    printf("[rhythm] init K=%d.%d min=%dms max=%dms cnt=%d\n",
           TCFG_NOISE_FLOOR_K_X10 / 10, TCFG_NOISE_FLOOR_K_X10 % 10,
           TCFG_RHYTHM_MIN_MS, TCFG_RHYTHM_MAX_MS, TCFG_RHYTHM_MIN_CNT); // 打印生效参数便于核对
}

#endif /* TCFG_BEAT_LED_ENABLE */
