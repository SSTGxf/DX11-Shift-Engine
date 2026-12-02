// Hand-written AArch64 NEON/FMA real-time audio DSP kernels for Apple Silicon & ARM64:
//   1. shift_reverb_process_neon : 8-comb stereo Schroeder/Freeverb in 2 NEON regs (v16/v17)
//                                  + power-of-2 bitmask early reflections/predelay
//                                  + 2x2 stereo allpass diffusers.
//   2. shift_mix_loop_f32_neon   : 8-frame NEON/FMA f32 voice resampler with ld2/st2 stereo mix
//   3. shift_mix_loop_s16_neon   : 8-frame NEON/FMA s16 voice resampler using 1-load int16 pairs
//                                  + fixed-point `scvtf #15` (free 1/32768 scale) + ld2/st2.
//
// AAPCS64 ABI: x0 = params ptr. Never touches x18 (Apple platform register).

#include "fh1data/arm64_asm_macros.inc"

// ---- ReverbAsmParams offsets ----
#define REV_IN_STEREO   0
#define REV_OUT_STEREO  8
#define REV_EARLY_L     16
#define REV_EARLY_R     24
#define REV_PRE_L       32
#define REV_PRE_R       40
#define REV_COMB_RING   48
#define REV_AP_L0_BUF   56
#define REV_AP_L1_BUF   64
#define REV_AP_R0_BUF   72
#define REV_AP_R1_BUF   80
#define REV_FRAMES      88
#define REV_ADD_DRY     92
#define REV_ER_MASK     96
#define REV_ER_IDX      100
#define REV_PRE_MASK    104
#define REV_PRE_IDX     108
#define REV_PRE_DELAY   112
#define REV_COMB_MASK   116
#define REV_COMB_WIDX   120
#define REV_AP_L0_LEN   124
#define REV_AP_L0_IDX   128
#define REV_AP_L1_LEN   132
#define REV_AP_L1_IDX   136
#define REV_AP_R0_LEN   140
#define REV_AP_R0_IDX   144
#define REV_AP_R1_LEN   148
#define REV_AP_R1_IDX   152
#define REV_AP_FB       156
#define REV_SM          160
#define REV_TARGET_WET  164
#define REV_TARGET_DRY  168
#define REV_TARGET_ER   172
#define REV_WET_SM      176
#define REV_DRY_SM      180
#define REV_ER_SM       184
#define REV_ER_TAPS_L   192
#define REV_ER_TAPS_R   208
#define REV_COMB_DELAYS 224
#define REV_COMB_STORE  256
#define REV_COMB_FB     288
#define REV_COMB_DAMP   320
#define REV_COMB_OMD    352

// ---- MixLoopParams offsets ----
#define MIX_PCM         0
#define MIX_OUT_BUS     8
#define MIX_PCM_LEN     16
#define MIX_PHASE       24
#define MIX_RATE_RATIO  32
#define MIX_FRAMES      40
#define MIX_IS_MONO     44
#define MIX_GAIN        48
#define MIX_T_GAIN      52
#define MIX_PITCH       56
#define MIX_T_PITCH     60
#define MIX_LEFT        64
#define MIX_T_LEFT      68
#define MIX_RIGHT       72
#define MIX_T_RIGHT     76
#define MIX_SMOOTH      80
#define MIX_SMOOTH8     84

// ===========================================================================
// void shift_reverb_process_neon(ReverbAsmParams* p)
//   x0 = p
// ===========================================================================
ASM_FUNC_BEGIN(shift_reverb_process_neon)
    stp     x19, x20, [sp, #-64]!
    stp     x21, x22, [sp, #16]
    stp     x23, x24, [sp, #32]
    stp     x25, x26, [sp, #48]

    ldr     w19, [x0, #REV_FRAMES]
    cmp     w19, #0
    b.le    L_rev_done

    ldr     x1,  [x0, #REV_IN_STEREO]
    ldr     x2,  [x0, #REV_OUT_STEREO]
    ldr     x3,  [x0, #REV_COMB_RING]
    ldr     w20, [x0, #REV_ER_IDX]
    ldr     w21, [x0, #REV_PRE_IDX]
    ldr     w22, [x0, #REV_COMB_WIDX]
    ldr     w23, [x0, #REV_ER_MASK]
    ldr     w24, [x0, #REV_PRE_MASK]
    ldr     w25, [x0, #REV_COMB_MASK]
    ldr     w26, [x0, #REV_ADD_DRY]

    // Pin all 8 comb invariants in caller-saved NEON v16..v23 (zero d8..d15 spills!)
    ldp     q16, q17, [x0, #REV_COMB_STORE] // storeL[0..3], storeR[0..3]
    ldp     q18, q19, [x0, #REV_COMB_FB]    // fbL[0..3],    fbR[0..3]
    ldp     q20, q21, [x0, #REV_COMB_DAMP]  // dampL[0..3],  dampR[0..3]
    ldp     q22, q23, [x0, #REV_COMB_OMD]   // omdL[0..3],   omdR[0..3]

    // Pack [wet_s, dry_s, er_s, 0] in v24, [t_wet, t_dry, t_er, 0] in v25
    movi    v24.4s, #0
    ldr     s0, [x0, #REV_WET_SM]
    ins     v24.s[0], v0.s[0]
    ldr     s0, [x0, #REV_DRY_SM]
    ins     v24.s[1], v0.s[0]
    ldr     s0, [x0, #REV_ER_SM]
    ins     v24.s[2], v0.s[0]

    movi    v25.4s, #0
    ldr     s0, [x0, #REV_TARGET_WET]
    ins     v25.s[0], v0.s[0]
    ldr     s0, [x0, #REV_TARGET_DRY]
    ins     v25.s[1], v0.s[0]
    ldr     s0, [x0, #REV_TARGET_ER]
    ins     v25.s[2], v0.s[0]

    ldr     s0, [x0, #REV_SM]
    dup     v26.4s, v0.s[0]                 // sm broadcast
    ldr     q27, L_rev_er_weights           // [0.50, -0.35, 0.25, -0.18]
    ldr     s28, [x0, #REV_AP_FB]           // ap_fb
    ldr     q31, L_rev_consts               // [0.5, 0.25, 1e-5, 0.0]

.p2align 4
L_rev_loop:
    // 1. Parameter smoothers: sm_vec += (target - sm_vec) * sm
    fsub    v0.4s, v25.4s, v24.4s
    fmla    v24.4s, v0.4s, v26.4s

    // Load stereo input [in_l, in_r]
    ldp     s4, s5, [x1], #8

    // 2. Early reflections (power-of-2 bitmask — zero udiv!)
    movi    v29.4s, #0                      // v29 = [in_l, in_r, er_l, er_r]
    ins     v29.s[0], v4.s[0]
    ins     v29.s[1], v5.s[0]

    ldr     x4, [x0, #REV_EARLY_L]
    ldr     x5, [x0, #REV_EARLY_R]
    str     s4, [x4, x20, lsl #2]
    str     s5, [x5, x20, lsl #2]

    // Check early_smooth > 1e-5
    dup     s0, v24.s[2]
    dup     s1, v31.s[2]
    fcmp    s0, s1
    b.le    L_rev_er_adv

    // 4 taps L
    ldr     w6, [x0, #REV_ER_TAPS_L + 0]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s0, [x4, x6, lsl #2]
    ldr     w6, [x0, #REV_ER_TAPS_L + 4]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s1, [x4, x6, lsl #2]
    ins     v0.s[1], v1.s[0]
    ldr     w6, [x0, #REV_ER_TAPS_L + 8]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s1, [x4, x6, lsl #2]
    ins     v0.s[2], v1.s[0]
    ldr     w6, [x0, #REV_ER_TAPS_L + 12]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s1, [x4, x6, lsl #2]
    ins     v0.s[3], v1.s[0]
    fmul    v0.4s, v0.4s, v27.4s
    faddp   v0.4s, v0.4s, v0.4s
    faddp   s0, v0.2s
    ins     v29.s[2], v0.s[0]               // er_l

    // 4 taps R
    ldr     w6, [x0, #REV_ER_TAPS_R + 0]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s0, [x5, x6, lsl #2]
    ldr     w6, [x0, #REV_ER_TAPS_R + 4]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s1, [x5, x6, lsl #2]
    ins     v0.s[1], v1.s[0]
    ldr     w6, [x0, #REV_ER_TAPS_R + 8]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s1, [x5, x6, lsl #2]
    ins     v0.s[2], v1.s[0]
    ldr     w6, [x0, #REV_ER_TAPS_R + 12]
    sub     w6, w20, w6
    and     w6, w6, w23
    ldr     s1, [x5, x6, lsl #2]
    ins     v0.s[3], v1.s[0]
    fmul    v0.4s, v0.4s, v27.4s
    faddp   v0.4s, v0.4s, v0.4s
    faddp   s0, v0.2s
    ins     v29.s[3], v0.s[0]               // er_r

L_rev_er_adv:
    add     w20, w20, #1
    and     w20, w20, w23

    // 3. Predelay (power-of-2 bitmask — zero udiv!)
    ldr     x4, [x0, #REV_PRE_L]
    ldr     x5, [x0, #REV_PRE_R]
    str     s4, [x4, x21, lsl #2]
    str     s5, [x5, x21, lsl #2]
    ldr     w6, [x0, #REV_PRE_DELAY]
    sub     w6, w21, w6
    and     w6, w6, w24
    ldr     s0, [x4, x6, lsl #2]
    ldr     s1, [x5, x6, lsl #2]
    fadd    s0, s0, s1
    fmul    s0, s0, v31.s[0]                // mono_in = 0.5 * (pre_l + pre_r)
    add     w21, w21, #1
    and     w21, w21, w24

    // 4. 8 Parallel Damped Combs in TWO 128-bit NEON registers (4L in v2, 4R in v3)!
    //    ring layout: comb_ring[frame * 8 + lane] (32 B/frame)
    ldr     w6, [x0, #REV_COMB_DELAYS + 0]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s2, [x7, #0]

    ldr     w6, [x0, #REV_COMB_DELAYS + 4]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s1, [x7, #4]
    ins     v2.s[1], v1.s[0]

    ldr     w6, [x0, #REV_COMB_DELAYS + 8]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s1, [x7, #8]
    ins     v2.s[2], v1.s[0]

    ldr     w6, [x0, #REV_COMB_DELAYS + 12]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s1, [x7, #12]
    ins     v2.s[3], v1.s[0]

    ldr     w6, [x0, #REV_COMB_DELAYS + 16]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s3, [x7, #16]

    ldr     w6, [x0, #REV_COMB_DELAYS + 20]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s1, [x7, #20]
    ins     v3.s[1], v1.s[0]

    ldr     w6, [x0, #REV_COMB_DELAYS + 24]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s1, [x7, #24]
    ins     v3.s[2], v1.s[0]

    ldr     w6, [x0, #REV_COMB_DELAYS + 28]
    sub     w6, w22, w6
    and     w6, w6, w25
    add     x7, x3, x6, lsl #5
    ldr     s1, [x7, #28]
    ins     v3.s[3], v1.s[0]

    // filter_store = out * (1 - damp) + filter_store * damp (all 8 combs in parallel!)
    fmul    v4.4s, v2.4s, v22.4s
    fmul    v5.4s, v3.4s, v23.4s
    fmla    v4.4s, v16.4s, v20.4s
    fmla    v5.4s, v17.4s, v21.4s
    mov     v16.16b, v4.16b
    mov     v17.16b, v5.16b

    // write_val = mono_in + filter_store * feedback -> single 32 B stp!
    dup     v6.4s, v0.s[0]
    mov     v7.16b, v6.16b
    fmla    v6.4s, v16.4s, v18.4s
    fmla    v7.4s, v17.4s, v19.4s
    add     x7, x3, x22, lsl #5
    stp     q6, q7, [x7]
    add     w22, w22, #1
    and     w22, w22, w25

    // Sum 4L -> wl (s2), 4R -> wr (s3), * 0.25
    faddp   v2.4s, v2.4s, v3.4s             // [L0+L1, L2+L3, R0+R1, R2+R3]
    faddp   v2.4s, v2.4s, v2.4s             // [sumL, sumR, sumL, sumR]
    fmul    v2.4s, v2.4s, v31.s[1]          // * 0.25 -> s2 = wl, v2.s[1] = wr
    dup     s3, v2.s[1]                     // s3 = wr

    // 5. 2x2 Series Allpass Diffusers (branchless csel wrap)
    // AP L0
    ldr     x4, [x0, #REV_AP_L0_BUF]
    ldr     w6, [x0, #REV_AP_L0_IDX]
    ldr     w7, [x0, #REV_AP_L0_LEN]
    ldr     s0, [x4, x6, lsl #2]            // bufout
    fmadd   s1, s28, s0, s2                 // v = wl + g * bufout
    str     s1, [x4, x6, lsl #2]
    fmsub   s2, s28, s1, s0                 // wl = bufout - g * v
    add     w6, w6, #1
    cmp     w6, w7
    csel    w6, wzr, w6, hs
    str     w6, [x0, #REV_AP_L0_IDX]

    // AP L1
    ldr     x4, [x0, #REV_AP_L1_BUF]
    ldr     w6, [x0, #REV_AP_L1_IDX]
    ldr     w7, [x0, #REV_AP_L1_LEN]
    ldr     s0, [x4, x6, lsl #2]
    fmadd   s1, s28, s0, s2
    str     s1, [x4, x6, lsl #2]
    fmsub   s2, s28, s1, s0
    add     w6, w6, #1
    cmp     w6, w7
    csel    w6, wzr, w6, hs
    str     w6, [x0, #REV_AP_L1_IDX]

    // AP R0
    ldr     x4, [x0, #REV_AP_R0_BUF]
    ldr     w6, [x0, #REV_AP_R0_IDX]
    ldr     w7, [x0, #REV_AP_R0_LEN]
    ldr     s0, [x4, x6, lsl #2]
    fmadd   s1, s28, s0, s3
    str     s1, [x4, x6, lsl #2]
    fmsub   s3, s28, s1, s0
    add     w6, w6, #1
    cmp     w6, w7
    csel    w6, wzr, w6, hs
    str     w6, [x0, #REV_AP_R0_IDX]

    // AP R1
    ldr     x4, [x0, #REV_AP_R1_BUF]
    ldr     w6, [x0, #REV_AP_R1_IDX]
    ldr     w7, [x0, #REV_AP_R1_LEN]
    ldr     s0, [x4, x6, lsl #2]
    fmadd   s1, s28, s0, s3
    str     s1, [x4, x6, lsl #2]
    fmsub   s3, s28, s1, s0
    add     w6, w6, #1
    cmp     w6, w7
    csel    w6, wzr, w6, hs
    str     w6, [x0, #REV_AP_R1_IDX]

    // 6. Final stereo blend: out = wl*wet + er*early (+ in*dry)
    ins     v2.s[1], v3.s[0]                // v2.2s = [wl, wr]
    fmul    v2.2s, v2.2s, v24.s[0]          // * wet_smooth
    ext     v1.16b, v29.16b, v29.16b, #8    // v1.2s = [er_l, er_r]
    fmla    v2.2s, v1.2s, v24.s[2]          // + er * early_smooth
    cbz     w26, L_rev_store
    fmla    v2.2s, v29.2s, v24.s[1]         // + in * dry_smooth
L_rev_store:
    str     d2, [x2], #8

    subs    w19, w19, #1
    b.ne    L_rev_loop

    // Persist updated state
    str     w20, [x0, #REV_ER_IDX]
    str     w21, [x0, #REV_PRE_IDX]
    str     w22, [x0, #REV_COMB_WIDX]
    stp     q16, q17, [x0, #REV_COMB_STORE]
    str     s24, [x0, #REV_WET_SM]
    dup     s0, v24.s[1]
    str     s0, [x0, #REV_DRY_SM]
    dup     s0, v24.s[2]
    str     s0, [x0, #REV_ER_SM]

L_rev_done:
    ldp     x25, x26, [sp, #48]
    ldp     x23, x24, [sp, #32]
    ldp     x21, x22, [sp, #16]
    ldp     x19, x20, [sp], #64
    ret
ASM_FUNC_END(shift_reverb_process_neon)


// ===========================================================================
// Macro generating shift_mix_loop_f32_neon (IS_S16=0) and shift_mix_loop_s16_neon (IS_S16=1)
// Exploits ARM64 native ld2/st2 stereo deinterleave-accumulate and scvtf #15!
// ===========================================================================
.macro DEFINE_MIX_LOOP_NEON name, is_s16
ASM_FUNC_BEGIN(\name)
    stp     x19, x20, [sp, #-48]!
    stp     x21, x22, [sp, #16]
    stp     x23, x24, [sp, #32]

    ldr     x1,  [x0, #MIX_PCM]             // pcm ptr
    ldr     x2,  [x0, #MIX_OUT_BUS]         // out_bus ptr
    ldr     x3,  [x0, #MIX_PCM_LEN]         // n
    ldr     w4,  [x0, #MIX_FRAMES]          // rem frames
    ldr     w5,  [x0, #MIX_IS_MONO]
    cmp     w4, #0
    b.le    L_done_\name

    // Pin scalar state in caller-saved NEON v16..v23 (zero d8..d15 spills!)
    ldr     d16, [x0, #MIX_PHASE]           // phase (double)
    ldr     d17, [x0, #MIX_RATE_RATIO]      // rate_ratio (double)
    ucvtf   d18, x3                         // double(n)
    sub     x6, x3, #1
    ucvtf   d19, x6                         // double(n - 1)
    ldr     s20, [x0, #MIX_GAIN]
    ldr     s21, [x0, #MIX_PITCH]
    ldr     s22, [x0, #MIX_LEFT]
    ldr     s23, [x0, #MIX_RIGHT]

    // Constants in v24..v31
    ldr     q24, L_mix_lane_1to4            // [1, 2, 3, 4]
    ldr     q25, L_mix_lane_5to8            // [5, 6, 7, 8]
    ldr     q26, L_mix_consts               // [0.5, 0.125, 1e-5, 0.0]
    ldr     q27, L_mix_lane01d              // [0.0, 1.0] (double)
    ldr     q28, L_mix_lane23d              // [2.0, 3.0] (double)
    ldr     q29, L_mix_lane45d              // [4.0, 5.0] (double)
    ldr     q30, L_mix_lane67d              // [6.0, 7.0] (double)
    ldr     d31, L_mix_8d                   // 8.0 (double)

    cmp     x3, #2
    b.lo    L_tail_\name
    cmp     w4, #8
    b.lt    L_tail_\name

.p2align 4
L_vec8_\name:
    // Compute chunk pitch & phase step (avg of p_1..p_8 = pitch + 9/16 * dp)
    ldr     s0, [x0, #MIX_T_PITCH]
    fsub    s0, s0, s21
    ldr     s1, [x0, #MIX_SMOOTH8]
    fmul    s1, s0, s1                      // dp
    fadd    s0, s21, s1                     // next_pitch
    fmul    s2, s1, v26.s[0]                // 0.5625 * dp
    fadd    s2, s21, s2                     // avg_pitch = pitch + 9/16 * dp
    fcvt    d2, s2
    fmul    d2, d2, d17                     // step (double)

    // Fast no-wrap check: end_phase = phase + 8.0 * step < n - 1
    fmadd   d3, d2, d31, d16
    fcmp    d3, d19
    b.hs    L_wrap8_\name

    // Commit updated pitch & phase
    fmov    s21, s0
    dup     v6.2d, v16.d[0]                 // phase broadcast (2d)
    dup     v7.2d, v2.d[0]                  // step broadcast (2d)
    fmov    d16, d3                         // phase = end_phase

    // Compute 8 exact double phases -> int64 indices (x7..x14) + float32 fracs (v4, v5)
    mov     v0.16b, v6.16b
    fmla    v0.2d, v7.2d, v27.2d            // ph[0..1]
    mov     v1.16b, v6.16b
    fmla    v1.2d, v7.2d, v28.2d            // ph[2..3]
    mov     v2.16b, v6.16b
    fmla    v2.2d, v7.2d, v29.2d            // ph[4..5]
    mov     v3.16b, v6.16b
    fmla    v3.2d, v7.2d, v30.2d            // ph[6..7]

    fcvtzs  v6.2d, v0.2d
    scvtf   v7.2d, v6.2d
    fsub    v0.2d, v0.2d, v7.2d
    fcvtn   v4.2s, v0.2d                    // frac[0..1]
    umov    x7,  v6.d[0]
    umov    x8,  v6.d[1]

    fcvtzs  v6.2d, v1.2d
    scvtf   v7.2d, v6.2d
    fsub    v1.2d, v1.2d, v7.2d
    fcvtn2  v4.4s, v1.2d                    // frac[0..3] in v4!
    umov    x9,  v6.d[0]
    umov    x10, v6.d[1]

    fcvtzs  v6.2d, v2.2d
    scvtf   v7.2d, v6.2d
    fsub    v2.2d, v2.2d, v7.2d
    fcvtn   v5.2s, v2.2d                    // frac[4..5]
    umov    x11, v6.d[0]
    umov    x12, v6.d[1]

    fcvtzs  v6.2d, v3.2d
    scvtf   v7.2d, v6.2d
    fsub    v3.2d, v3.2d, v7.2d
    fcvtn2  v5.4s, v3.2d                    // frac[4..7] in v5!
    umov    x13, v6.d[0]
    umov    x14, v6.d[1]

    // Gather and linearly interpolate 8 samples -> v0 (lanes 0..3), v1 (lanes 4..7)
.if \is_s16 == 0
    add     x15, x1, x7,  lsl #2
    ldp     s0, s2, [x15]
    add     x15, x1, x8,  lsl #2
    ldp     s6, s7, [x15]
    ins     v0.s[1], v6.s[0]
    ins     v2.s[1], v7.s[0]
    add     x15, x1, x9,  lsl #2
    ldp     s6, s7, [x15]
    ins     v0.s[2], v6.s[0]
    ins     v2.s[2], v7.s[0]
    add     x15, x1, x10, lsl #2
    ldp     s6, s7, [x15]
    ins     v0.s[3], v6.s[0]
    ins     v2.s[3], v7.s[0]
    fsub    v2.4s, v2.4s, v0.4s
    fmla    v0.4s, v2.4s, v4.4s             // v0 = interp[0..3]

    add     x15, x1, x11, lsl #2
    ldp     s1, s3, [x15]
    add     x15, x1, x12, lsl #2
    ldp     s6, s7, [x15]
    ins     v1.s[1], v6.s[0]
    ins     v3.s[1], v7.s[0]
    add     x15, x1, x13, lsl #2
    ldp     s6, s7, [x15]
    ins     v1.s[2], v6.s[0]
    ins     v3.s[2], v7.s[0]
    add     x15, x1, x14, lsl #2
    ldp     s6, s7, [x15]
    ins     v1.s[3], v6.s[0]
    ins     v3.s[3], v7.s[0]
    fsub    v3.4s, v3.4s, v1.4s
    fmla    v1.4s, v3.4s, v5.4s             // v1 = interp[4..7]
.else
    // Single 32-bit load gets packed (s16[k], s16[k+1]); scvtf #15 scales by 1/32768 for FREE!
    add     x15, x1, x7,  lsl #1
    ldr     w19, [x15]
    add     x15, x1, x8,  lsl #1
    ldr     w20, [x15]
    add     x15, x1, x9,  lsl #1
    ldr     w21, [x15]
    add     x15, x1, x10, lsl #1
    ldr     w22, [x15]
    ins     v2.s[0], w19
    ins     v2.s[1], w20
    ins     v2.s[2], w21
    ins     v2.s[3], w22
    shl     v0.4s, v2.4s, #16
    sshr    v0.4s, v0.4s, #16
    sshr    v2.4s, v2.4s, #16
    scvtf   v0.4s, v0.4s, #15               // a[0..3] / 32768.0f
    scvtf   v2.4s, v2.4s, #15               // b[0..3] / 32768.0f
    fsub    v2.4s, v2.4s, v0.4s
    fmla    v0.4s, v2.4s, v4.4s             // v0 = interp[0..3]

    add     x15, x1, x11, lsl #1
    ldr     w19, [x15]
    add     x15, x1, x12, lsl #1
    ldr     w20, [x15]
    add     x15, x1, x13, lsl #1
    ldr     w21, [x15]
    add     x15, x1, x14, lsl #1
    ldr     w22, [x15]
    ins     v3.s[0], w19
    ins     v3.s[1], w20
    ins     v3.s[2], w21
    ins     v3.s[3], w22
    shl     v1.4s, v3.4s, #16
    sshr    v1.4s, v1.4s, #16
    sshr    v3.4s, v3.4s, #16
    scvtf   v1.4s, v1.4s, #15
    scvtf   v3.4s, v3.4s, #15
    fsub    v3.4s, v3.4s, v1.4s
    fmla    v1.4s, v3.4s, v5.4s             // v1 = interp[4..7]
.endif

    // Apply ramped gain[0..7] -> v0, v1 and commit next_gain (s20)
    ldr     s2, [x0, #MIX_T_GAIN]
    fsub    s2, s2, s20
    ldr     s3, [x0, #MIX_SMOOTH8]
    fmul    s2, s2, s3                      // delta_gain
    fadd    s6, s20, s2                     // next_gain
    fmul    s2, s2, v26.s[1]                // dg = delta_gain * 0.125
    dup     v3.4s, v20.s[0]                 // gain broadcast
    mov     v4.16b, v3.16b
    dup     v2.4s, v2.s[0]                  // dg broadcast
    fmla    v3.4s, v2.4s, v24.4s            // gain[0..3]
    fmla    v4.4s, v2.4s, v25.4s            // gain[4..7]
    fmov    s20, s6                         // commit next_gain

    // Mask lanes where gain <= 1e-5
    dup     v5.4s, v26.s[2]
    fcmgt   v6.4s, v3.4s, v5.4s
    fcmgt   v7.4s, v4.4s, v5.4s
    and     v3.16b, v3.16b, v6.16b
    and     v4.16b, v4.16b, v7.16b
    fmul    v0.4s, v0.4s, v3.4s             // s[0..3]
    fmul    v1.4s, v1.4s, v4.4s             // s[4..7]

    cbnz    w5, L_mono8_\name

    // Stereo ramped left (v2, v3) and right (v4, v5)
    ldr     s6, [x0, #MIX_T_LEFT]
    fsub    s6, s6, s22
    ldr     s7, [x0, #MIX_SMOOTH8]
    fmul    s6, s6, s7
    fadd    s7, s22, s6                     // next_left
    fmul    s6, s6, v26.s[1]                // dl
    dup     v2.4s, v22.s[0]
    mov     v3.16b, v2.16b
    dup     v6.4s, v6.s[0]
    fmla    v2.4s, v6.4s, v24.4s            // left[0..3]
    fmla    v3.4s, v6.4s, v25.4s            // left[4..7]
    fmov    s22, s7

    ldr     s6, [x0, #MIX_T_RIGHT]
    fsub    s6, s6, s23
    ldr     s7, [x0, #MIX_SMOOTH8]
    fmul    s6, s6, s7
    fadd    s7, s23, s6                     // next_right
    fmul    s6, s6, v26.s[1]                // dr
    dup     v4.4s, v23.s[0]
    mov     v5.16b, v4.16b
    dup     v6.4s, v6.s[0]
    fmla    v4.4s, v6.4s, v24.4s            // right[0..3]
    fmla    v5.4s, v6.4s, v25.4s            // right[4..7]
    fmov    s23, s7

    // Native NEON ld2/st2 stereo deinterleave-accumulate-reinterleave (ZERO shuffles!)
    ld2     {v6.4s, v7.4s}, [x2]
    fmla    v6.4s, v0.4s, v2.4s
    fmla    v7.4s, v0.4s, v4.4s
    st2     {v6.4s, v7.4s}, [x2], #32

    ld2     {v6.4s, v7.4s}, [x2]
    fmla    v6.4s, v1.4s, v3.4s
    fmla    v7.4s, v1.4s, v5.4s
    st2     {v6.4s, v7.4s}, [x2], #32
    b       L_next8_\name

L_mono8_\name:
    ldp     q6, q7, [x2]
    fadd    v6.4s, v6.4s, v0.4s
    fadd    v7.4s, v7.4s, v1.4s
    stp     q6, q7, [x2], #32

L_next8_\name:
    sub     w4, w4, #8
    cmp     w4, #8
    b.ge    L_vec8_\name
    b       L_tail_\name

L_wrap8_\name:
    mov     w6, #8
    b       L_scalar_run_\name

L_tail_\name:
    mov     w6, w4

L_scalar_run_\name:
    cmp     w6, #0
    b.le    L_persist_\name
    sub     w4, w4, w6

.p2align 4
L_scalar_loop_\name:
    ldr     s0, [x0, #MIX_SMOOTH]
    ldr     s1, [x0, #MIX_T_GAIN]
    fsub    s1, s1, s20
    fmadd   s20, s1, s0, s20
    ldr     s1, [x0, #MIX_T_PITCH]
    fsub    s1, s1, s21
    fmadd   s21, s1, s0, s21
    ldr     s1, [x0, #MIX_T_LEFT]
    fsub    s1, s1, s22
    fmadd   s22, s1, s0, s22
    ldr     s1, [x0, #MIX_T_RIGHT]
    fsub    s1, s1, s23
    fmadd   s23, s1, s0, s23

    dup     s1, v26.s[2]
    fcmp    s20, s1
    b.le    L_scalar_skip_\name

    fcvtzu  x7, d16                         // k = size_t(phase)
    ucvtf   d1, x7
    fsub    d1, d16, d1
    fcvt    s1, d1                          // frac (float)

    // Wrap k into [0, n-1]
    cmp     x7, x3
    b.lo    L_k_ok_\name
    udiv    x8, x7, x3
    msub    x7, x8, x3, x7
L_k_ok_\name:
    add     x8, x7, #1
    cmp     x8, x3
    csel    x8, xzr, x8, hs

.if \is_s16 == 0
    ldr     s0, [x1, x7, lsl #2]
    ldr     s2, [x1, x8, lsl #2]
    fsub    s2, s2, s0
    fmadd   s0, s2, s1, s0
.else
    ldrsh   w9,  [x1, x7, lsl #1]
    ldrsh   w10, [x1, x8, lsl #1]
    scvtf   s0, w9,  #15
    scvtf   s2, w10, #15
    fsub    s2, s2, s0
    fmadd   s0, s2, s1, s0
.endif
    fmul    s0, s0, s20                     // s = sample * gain

    cbnz    w5, L_scalar_mono_\name
    ldp     s2, s3, [x2]
    fmadd   s2, s0, s22, s2
    fmadd   s3, s0, s23, s3
    stp     s2, s3, [x2], #8
    b       L_scalar_adv_\name

L_scalar_mono_\name:
    ldr     s2, [x2]
    fadd    s2, s2, s0
    str     s2, [x2], #4
    b       L_scalar_adv_\name

L_scalar_skip_\name:
    mov     x9, #8
    mov     x10, #4
    cmp     w5, #0
    csel    x9, x10, x9, ne
    add     x2, x2, x9

L_scalar_adv_\name:
    fcvt    d0, s21
    fmadd   d16, d0, d17, d16
L_wrap_ph_\name:
    fcmp    d16, d18
    b.lo    L_ph_ok_\name
    fsub    d16, d16, d18
    b       L_wrap_ph_\name
L_ph_ok_\name:
    subs    w6, w6, #1
    b.ne    L_scalar_loop_\name

    cmp     x3, #2
    b.lo    L_tail_\name
    cmp     w4, #8
    b.ge    L_vec8_\name
    b       L_tail_\name

L_persist_\name:
    str     d16, [x0, #MIX_PHASE]
    str     s20, [x0, #MIX_GAIN]
    str     s21, [x0, #MIX_PITCH]
    str     s22, [x0, #MIX_LEFT]
    str     s23, [x0, #MIX_RIGHT]

L_done_\name:
    ldp     x23, x24, [sp, #32]
    ldp     x21, x22, [sp, #16]
    ldp     x19, x20, [sp], #48
    ret
ASM_FUNC_END(\name)
.endm

DEFINE_MIX_LOOP_NEON shift_mix_loop_f32_neon, 0
DEFINE_MIX_LOOP_NEON shift_mix_loop_s16_neon, 1

.p2align 4
L_rev_er_weights:
    .float 0.50, -0.35, 0.25, -0.18
L_rev_consts:
    .float 0.5, 0.25, 1.0e-5, 0.0
L_mix_lane_1to4:
    .float 1.0, 2.0, 3.0, 4.0
L_mix_lane_5to8:
    .float 5.0, 6.0, 7.0, 8.0
L_mix_consts:
    .float 0.5625, 0.125, 1.0e-5, 0.0
L_mix_lane01d:
    .double 0.0, 1.0
L_mix_lane23d:
    .double 2.0, 3.0
L_mix_lane45d:
    .double 4.0, 5.0
L_mix_lane67d:
    .double 6.0, 7.0
L_mix_8d:
    .double 8.0
