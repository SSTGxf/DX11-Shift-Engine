// Hand-written AArch64 NEON/FMA livery triangle rasterizer and ld4/st4
// Porter-Duff RGBA8 compositor kernels tuned for Apple Silicon (M1-M4) & ARM64.
//
// Key Apple Silicon optimizations:
//   - 8-pixel-wide unrolled triangle rasterizer (2x4 NEON lanes in parallel)
//     with zero `umaxv` cross-domain stalls (uses 1-cycle `xtn`+`fmov x, d`
//     over all 8 pixels at once and eliminates the second zero-check stall).
//   - Native ARM64 NEON `ld4`/`st4` RGBA8 deinterleave/reinterleave in
//     composite_row with `fmov x, d3; cbz` 8-pixel transparent fast-skip
//     and hardware `frecpe`/`frecps` NR reciprocal (zero `fdiv`!).
//
// AAPCS64 ABI: x0 = params ptr. Never touches x18.

#include "fh1data/arm64_asm_macros.inc"

// ---- LiveryTriParams offsets ----
#define LT_DST        0
#define LT_STRIDE     8
#define LT_X0         12
#define LT_X1         16
#define LT_Y0         20
#define LT_Y1         24
#define LT_COLOR_RGB  28
#define LT_ALPHA255   32
#define LT_D0_START   36
#define LT_D0_DX      40
#define LT_D0_DY      44
#define LT_D1_START   48
#define LT_D1_DX      52
#define LT_D1_DY      56
#define LT_D2_START   60
#define LT_D2_DX      64
#define LT_D2_DY      68

// ---- LiveryCompRowParams offsets ----
#define LC_SRC        0
#define LC_DST        8
#define LC_MASK       16
#define LC_COUNT      24
#define LC_IS_MASK    28
#define LC_ALPHA_SC   32

// ===========================================================================
// void shift_livery_raster_tri_neon(const LiveryTriParams* p)
//   x0 = p
// 8-pixel-wide unrolled inner loop (2x4 NEON) + 4-pixel masked tail.
// ===========================================================================
ASM_FUNC_BEGIN(shift_livery_raster_tri_neon)
    ldr     w1, [x0, #LT_Y1]
    ldr     w2, [x0, #LT_Y0]
    subs    w1, w1, w2
    b.lt    L_lt_early_ret
    add     w1, w1, #1                      // w1 = num_rows

    ldr     w3, [x0, #LT_X1]
    ldr     w4, [x0, #LT_X0]
    subs    w3, w3, w4
    b.lt    L_lt_early_ret
    add     w3, w3, #1                      // w3 = span_width

    stp     d8,  d9,  [sp, #-64]!
    stp     d10, d11, [sp, #16]
    stp     d12, d13, [sp, #32]
    stp     d14, d15, [sp, #48]

    // x5 = dst + y0 * stride_bytes + x0 * 4; x7 = stride_bytes
    ldrsw   x7, [x0, #LT_STRIDE]
    sxtw    x2, w2
    mul     x5, x2, x7
    sxtw    x4, w4
    add     x5, x5, x4, lsl #2
    ldr     x6, [x0, #LT_DST]
    add     x5, x6, x5

    ldr     q0, L_liv_lane_lo               // [0, 1, 2, 3]
    ldr     q1, L_liv_lane_hi               // [4, 5, 6, 7]
    fmov    v2.4s, #8.0
    fmov    v3.4s, #4.0

    // d0: row_start_lo (v16), row_start_hi (v13), step8 (v22), step4 (v10)
    ldr     s4, [x0, #LT_D0_START]
    dup     v16.4s, v4.s[0]
    mov     v13.16b, v16.16b
    ldr     s4, [x0, #LT_D0_DX]
    dup     v22.4s, v4.s[0]
    fmla    v16.4s, v22.4s, v0.4s
    fmla    v13.4s, v22.4s, v1.4s
    fmul    v10.4s, v22.4s, v3.4s           // 4 * d0_dx
    fmul    v22.4s, v22.4s, v2.4s           // 8 * d0_dx

    // d1: row_start_lo (v17), row_start_hi (v14), step8 (v23), step4 (v11)
    ldr     s4, [x0, #LT_D1_START]
    dup     v17.4s, v4.s[0]
    mov     v14.16b, v17.16b
    ldr     s4, [x0, #LT_D1_DX]
    dup     v23.4s, v4.s[0]
    fmla    v17.4s, v23.4s, v0.4s
    fmla    v14.4s, v23.4s, v1.4s
    fmul    v11.4s, v23.4s, v3.4s           // 4 * d1_dx
    fmul    v23.4s, v23.4s, v2.4s           // 8 * d1_dx

    // d2: row_start_lo (v18), row_start_hi (v15), step8 (v24), step4 (v12)
    ldr     s4, [x0, #LT_D2_START]
    dup     v18.4s, v4.s[0]
    mov     v15.16b, v18.16b
    ldr     s4, [x0, #LT_D2_DX]
    dup     v24.4s, v4.s[0]
    fmla    v18.4s, v24.4s, v0.4s
    fmla    v15.4s, v24.4s, v1.4s
    fmul    v12.4s, v24.4s, v3.4s           // 4 * d2_dx
    fmul    v24.4s, v24.4s, v2.4s           // 8 * d2_dx

    // Pack [d0_dy, d1_dy, d2_dy, 0] in v25
    ldr     s4, [x0, #LT_D0_DY]
    ins     v25.s[0], v4.s[0]
    ldr     s4, [x0, #LT_D1_DY]
    ins     v25.s[1], v4.s[0]
    ldr     s4, [x0, #LT_D2_DY]
    ins     v25.s[2], v4.s[0]

    ldr     s4, [x0, #LT_ALPHA255]
    dup     v26.4s, v4.s[0]                 // alpha255
    ldr     w8, [x0, #LT_COLOR_RGB]
    dup     v27.4s, w8                      // color_rgb
    ldr     q28, L_liv_tri_consts           // [-0.6, 0.5, 1.0, 0.0]
    dup     v8.4s, v28.s[0]                 // -0.6f
    dup     v9.4s, v28.s[1]                 // +0.5f
    mov     w8, #255
    dup     v29.4s, w8                      // 255 (int)
    ldr     w8, L_liv_rgb_mask
    dup     v30.4s, w8                      // 0x00FFFFFF
    ldr     q31, L_liv_lane_i               // [0, 1, 2, 3]

.p2align 4
L_lt_row:
    mov     v19.16b, v16.16b                // d0_lo
    mov     v20.16b, v17.16b                // d1_lo
    mov     v21.16b, v18.16b                // d2_lo
    mov     v5.16b,  v13.16b                // d0_hi
    mov     v6.16b,  v14.16b                // d1_hi
    mov     v7.16b,  v15.16b                // d2_hi
    mov     x6, x5
    mov     w8, w3

    cmp     w8, #8
    b.lt    L_lt_tail4

    // ---- Fast unmasked 8-pixel-wide inner loop (zero umaxv!) ----
.p2align 4
L_lt_x8:
    fminnm  v0.4s, v19.4s, v20.4s
    fminnm  v1.4s, v5.4s,  v6.4s
    fminnm  v0.4s, v0.4s,  v21.4s           // dmin_lo
    fminnm  v1.4s, v1.4s,  v7.4s            // dmin_hi
    fcmge   v2.4s, v0.4s,  v8.4s            // mask_lo (dmin >= -0.6)
    fcmge   v3.4s, v1.4s,  v8.4s            // mask_hi

    // Pack 8 lane masks -> 8 bytes in d4 -> single 64-bit fmov test (NO umaxv!)
    xtn     v4.4h, v2.4s
    xtn2    v4.8h, v3.4s
    xtn     v4.8b, v4.8h
    fmov    x9, d4
    cbz     x9, L_lt_next_x8

    // cov = clamp(dmin + 0.5, 0.0, 1.0) on BOTH halves in parallel
    fadd    v0.4s, v0.4s, v9.4s
    fadd    v1.4s, v1.4s, v9.4s
    movi    v4.4s, #0
    fmaxnm  v0.4s, v0.4s, v4.4s
    fmaxnm  v1.4s, v1.4s, v4.4s
    fmov    v4.4s, #1.0
    fminnm  v0.4s, v0.4s, v4.4s
    fminnm  v1.4s, v1.4s, v4.4s

    // add_u8 = clamp(round(cov * alpha255), 0, 255) & mask
    fmul    v0.4s, v0.4s, v26.4s
    fmul    v1.4s, v1.4s, v26.4s
    fcvtnu  v0.4s, v0.4s
    fcvtnu  v1.4s, v1.4s
    umin    v0.4s, v0.4s, v29.4s
    umin    v1.4s, v1.4s, v29.4s
    and     v0.16b, v0.16b, v2.16b          // add_lo
    and     v1.16b, v1.16b, v3.16b          // add_hi

    // Load 8 RGBA8 pixels (32 B) in ONE ldp q,q!
    ldp     q2, q3, [x6]

    // Blend lo 4 pixels (v2); v28 is free scratch since 1.0 uses fmov #1.0!
    ushr    v4.4s, v2.4s, #24               // prev_a_lo
    cmhs    v28.4s, v0.4s, v4.4s            // add_lo >= prev_a_lo
    add     v4.4s, v4.4s, v0.4s
    umin    v4.4s, v4.4s, v29.4s            // next_a_lo
    cmgt    v0.4s, v0.4s, #0                // add_lo > 0
    and     v28.16b, v28.16b, v0.16b        // take_rgb_lo
    and     v2.16b, v2.16b, v30.16b
    bit     v2.16b, v27.16b, v28.16b
    shl     v4.4s, v4.4s, #24
    orr     v2.16b, v2.16b, v4.16b

    // Blend hi 4 pixels (v3)
    ushr    v4.4s, v3.4s, #24               // prev_a_hi
    cmhs    v28.4s, v1.4s, v4.4s            // add_hi >= prev_a_hi
    add     v4.4s, v4.4s, v1.4s
    umin    v4.4s, v4.4s, v29.4s            // next_a_hi
    cmgt    v1.4s, v1.4s, #0                // add_hi > 0
    and     v28.16b, v28.16b, v1.16b        // take_rgb_hi
    and     v3.16b, v3.16b, v30.16b
    bit     v3.16b, v27.16b, v28.16b
    shl     v4.4s, v4.4s, #24
    orr     v3.16b, v3.16b, v4.16b

    stp     q2, q3, [x6]

L_lt_next_x8:
    add     x6, x6, #32
    fadd    v19.4s, v19.4s, v22.4s
    fadd    v20.4s, v20.4s, v23.4s
    fadd    v21.4s, v21.4s, v24.4s
    fadd    v5.4s,  v5.4s,  v22.4s
    fadd    v6.4s,  v6.4s,  v23.4s
    fadd    v7.4s,  v7.4s,  v24.4s
    sub     w8, w8, #8
    cmp     w8, #8
    b.ge    L_lt_x8

    // ---- 4-pixel tail loop (0..7 remaining pixels) ----
L_lt_tail4:
    cmp     w8, #0
    b.le    L_lt_row_next

.p2align 4
L_lt_t4_loop:
    fminnm  v0.4s, v19.4s, v20.4s
    fminnm  v0.4s, v0.4s,  v21.4s
    fcmge   v2.4s, v0.4s,  v8.4s

    cmp     w8, #4
    b.ge    L_lt_t4_full
    dup     v3.4s, w8
    cmgt    v3.4s, v3.4s, v31.4s
    and     v2.16b, v2.16b, v3.16b
L_lt_t4_full:
    xtn     v4.4h, v2.4s
    fmov    x9, d4
    cbz     x9, L_lt_t4_next

    fadd    v0.4s, v0.4s, v9.4s
    movi    v3.4s, #0
    fmov    v4.4s, #1.0
    fmaxnm  v0.4s, v0.4s, v3.4s
    fminnm  v0.4s, v0.4s, v4.4s
    fmul    v0.4s, v0.4s, v26.4s
    fcvtnu  v0.4s, v0.4s
    umin    v0.4s, v0.4s, v29.4s
    and     v0.16b, v0.16b, v2.16b

    ldr     q4, [x6]
    ushr    v1.4s, v4.4s, #24
    cmhs    v28.4s, v0.4s, v1.4s
    add     v1.4s, v1.4s, v0.4s
    umin    v1.4s, v1.4s, v29.4s
    cmgt    v0.4s, v0.4s, #0
    and     v28.16b, v28.16b, v0.16b
    and     v4.16b, v4.16b, v30.16b
    bit     v4.16b, v27.16b, v28.16b
    shl     v1.4s, v1.4s, #24
    orr     v4.16b, v4.16b, v1.16b
    str     q4, [x6]

L_lt_t4_next:
    add     x6, x6, #16
    fadd    v19.4s, v19.4s, v10.4s
    fadd    v20.4s, v20.4s, v11.4s
    fadd    v21.4s, v21.4s, v12.4s
    subs    w8, w8, #4
    b.gt    L_lt_t4_loop

L_lt_row_next:
    // Advance BOTH lo and hi row starts by dy
    dup     v0.4s, v25.s[0]
    fadd    v16.4s, v16.4s, v0.4s
    fadd    v13.4s, v13.4s, v0.4s
    dup     v0.4s, v25.s[1]
    fadd    v17.4s, v17.4s, v0.4s
    fadd    v14.4s, v14.4s, v0.4s
    dup     v0.4s, v25.s[2]
    fadd    v18.4s, v18.4s, v0.4s
    fadd    v15.4s, v15.4s, v0.4s

    add     x5, x5, x7
    subs    w1, w1, #1
    b.ne    L_lt_row

    ldp     d14, d15, [sp, #48]
    ldp     d12, d13, [sp, #32]
    ldp     d10, d11, [sp, #16]
    ldp     d8,  d9,  [sp], #64
L_lt_early_ret:
    ret
ASM_FUNC_END(shift_livery_raster_tri_neon)


// ===========================================================================
// void shift_livery_composite_row_neon(const LiveryCompRowParams* p)
//   x0 = p
// Uses native ARM64 NEON ld4/st4 + single-instruction `fmov x6, d3; cbz`
// 8-pixel transparent skip (zero umaxv!) + hardware frecpe/frecps reciprocal.
// ===========================================================================
ASM_FUNC_BEGIN(shift_livery_composite_row_neon)
    ldr     x1, [x0, #LC_SRC]               // scratch row
    ldr     x2, [x0, #LC_DST]               // out_rgba row
    ldr     x3, [x0, #LC_MASK]              // mask row (or NULL)
    ldr     w4, [x0, #LC_COUNT]
    ldr     w5, [x0, #LC_IS_MASK]
    cmp     w4, #0
    b.le    L_lc_done

    ldr     s0, [x0, #LC_ALPHA_SC]
    dup     v26.4s, v0.s[0]                 // alpha_scale
    ldr     q27, L_liv_comp_consts          // [1.0, 1/255, 255.0, 1e-5]
    movi    v28.16b, #0                     // zero register for clearing scratch

    cmp     w4, #8
    b.lt    L_lc_tail

.p2align 4
L_lc_vec8:
    // Load 8 RGBA8 pixels deinterleaved into v0=R, v1=G, v2=B, v3=A (8 bytes each!)
    ld4     {v0.8b, v1.8b, v2.8b, v3.8b}, [x1]
    stp     q28, q28, [x1], #32             // clear 32 B of scratch in place!

    // Single-instruction 8-pixel all-transparent skip (NO umaxv!)
    fmov    x6, d3
    cbz     x6, L_lc_skip8

    // Convert src_a[0..7] -> float sa_lo (v16), sa_hi (v17)
    uxtl    v16.8h, v3.8b
    uxtl2   v17.4s, v16.8h
    uxtl    v16.4s, v16.4h
    ucvtf   v16.4s, v16.4s
    ucvtf   v17.4s, v17.4s
    fmul    v16.4s, v16.4s, v26.4s
    fmul    v17.4s, v17.4s, v26.4s

    cbz     x3, L_lc_nomask8
    ldr     d4, [x3], #8
    fmov    x6, d4
    cbz     x6, L_lc_next8_dst              // fast skip if all 8 mask bytes == 0!
    uxtl    v4.8h, v4.8b
    uxtl2   v5.4s, v4.8h
    uxtl    v4.4s, v4.4h
    ucvtf   v4.4s, v4.4s
    ucvtf   v5.4s, v5.4s
    fmul    v4.4s, v4.4s, v27.s[1]
    fmul    v5.4s, v5.4s, v27.s[1]
    fmul    v16.4s, v16.4s, v4.4s
    fmul    v17.4s, v17.4s, v5.4s

    // Only check active when mask was applied (might have zeroed all active lanes)
    fcmgt   v18.4s, v16.4s, #0.0
    fcmgt   v19.4s, v17.4s, #0.0
    xtn     v4.4h, v18.4s
    xtn2    v4.8h, v19.4s
    xtn     v4.8b, v4.8h
    fmov    x6, d4
    cbz     x6, L_lc_next8_dst
    b       L_lc_load_dst8

L_lc_nomask8:
    fcmgt   v18.4s, v16.4s, #0.0
    fcmgt   v19.4s, v17.4s, #0.0

L_lc_load_dst8:
    // Load 8 dst RGBA8 pixels deinterleaved into v4=dR, v5=dG, v6=dB, v7=dA
    ld4     {v4.8b, v5.8b, v6.8b, v7.8b}, [x2]
    cbnz    w5, L_lc_cutout8

    // ---- Porter-Duff source-over on 8 pixels (2x4 float) ----
    uxtl    v20.8h, v7.8b
    uxtl2   v21.4s, v20.8h
    uxtl    v20.4s, v20.4h
    ucvtf   v20.4s, v20.4s
    ucvtf   v21.4s, v21.4s
    fmul    v20.4s, v20.4s, v27.s[1]        // da_lo
    fmul    v21.4s, v21.4s, v27.s[1]        // da_hi

    dup     v22.4s, v27.s[0]                // 1.0
    fsub    v23.4s, v22.4s, v16.4s          // 1 - sa_lo
    fsub    v24.4s, v22.4s, v17.4s          // 1 - sa_hi
    fmul    v20.4s, v20.4s, v23.4s          // da_sc_lo
    fmul    v21.4s, v21.4s, v24.4s          // da_sc_hi
    fadd    v22.4s, v16.4s, v20.4s          // oa_lo
    fadd    v23.4s, v17.4s, v21.4s          // oa_hi

    dup     v24.4s, v27.s[3]                // 1e-5
    fcmgt   v25.4s, v22.4s, v24.4s
    and     v18.16b, v18.16b, v25.16b
    fcmgt   v25.4s, v23.4s, v24.4s
    and     v19.16b, v19.16b, v25.16b

    // Hardware frecpe + frecps NR for inv_oa (~23-bit precision, zero fdiv!)
    fmaxnm  v25.4s, v22.4s, v24.4s
    frecpe  v29.4s, v25.4s
    frecps  v30.4s, v25.4s, v29.4s
    fmul    v29.4s, v29.4s, v30.4s          // inv_oa_lo

    fmaxnm  v25.4s, v23.4s, v24.4s
    frecpe  v30.4s, v25.4s
    frecps  v31.4s, v25.4s, v30.4s
    fmul    v30.4s, v30.4s, v31.4s          // inv_oa_hi

    fmul    v16.4s, v16.4s, v29.4s          // ws_lo
    fmul    v17.4s, v17.4s, v30.4s          // ws_hi
    fmul    v20.4s, v20.4s, v29.4s          // wd_lo
    fmul    v21.4s, v21.4s, v30.4s          // wd_hi

    xtn     v31.4h, v18.4s
    xtn2    v31.8h, v19.4s
    xtn     v31.8b, v31.8h                  // v31.8b = byte active mask

    dup     v29.4s, v27.s[2]                // 255.0

    // Blend channel R
    uxtl    v24.8h, v0.8b
    uxtl2   v25.4s, v24.8h
    uxtl    v24.4s, v24.4h
    ucvtf   v24.4s, v24.4s
    ucvtf   v25.4s, v25.4s
    uxtl    v30.8h, v4.8b
    uxtl2   v18.4s, v30.8h
    uxtl    v30.4s, v30.4h
    ucvtf   v30.4s, v30.4s
    ucvtf   v18.4s, v18.4s
    fmul    v24.4s, v24.4s, v16.4s
    fmla    v24.4s, v30.4s, v20.4s
    fmul    v25.4s, v25.4s, v17.4s
    fmla    v25.4s, v18.4s, v21.4s
    fmaxnm  v24.4s, v24.4s, v28.4s
    fminnm  v24.4s, v24.4s, v29.4s
    fmaxnm  v25.4s, v25.4s, v28.4s
    fminnm  v25.4s, v25.4s, v29.4s
    fcvtzu  v24.4s, v24.4s
    fcvtzu  v25.4s, v25.4s
    uqxtn   v24.4h, v24.4s
    uqxtn2  v24.8h, v25.4s
    uqxtn   v24.8b, v24.8h
    bit     v4.8b, v24.8b, v31.8b

    // Blend channel G
    uxtl    v24.8h, v1.8b
    uxtl2   v25.4s, v24.8h
    uxtl    v24.4s, v24.4h
    ucvtf   v24.4s, v24.4s
    ucvtf   v25.4s, v25.4s
    uxtl    v30.8h, v5.8b
    uxtl2   v18.4s, v30.8h
    uxtl    v30.4s, v30.4h
    ucvtf   v30.4s, v30.4s
    ucvtf   v18.4s, v18.4s
    fmul    v24.4s, v24.4s, v16.4s
    fmla    v24.4s, v30.4s, v20.4s
    fmul    v25.4s, v25.4s, v17.4s
    fmla    v25.4s, v18.4s, v21.4s
    fmaxnm  v24.4s, v24.4s, v28.4s
    fminnm  v24.4s, v24.4s, v29.4s
    fmaxnm  v25.4s, v25.4s, v28.4s
    fminnm  v25.4s, v25.4s, v29.4s
    fcvtzu  v24.4s, v24.4s
    fcvtzu  v25.4s, v25.4s
    uqxtn   v24.4h, v24.4s
    uqxtn2  v24.8h, v25.4s
    uqxtn   v24.8b, v24.8h
    bit     v5.8b, v24.8b, v31.8b

    // Blend channel B
    uxtl    v24.8h, v2.8b
    uxtl2   v25.4s, v24.8h
    uxtl    v24.4s, v24.4h
    ucvtf   v24.4s, v24.4s
    ucvtf   v25.4s, v25.4s
    uxtl    v30.8h, v6.8b
    uxtl2   v18.4s, v30.8h
    uxtl    v30.4s, v30.4h
    ucvtf   v30.4s, v30.4s
    ucvtf   v18.4s, v18.4s
    fmul    v24.4s, v24.4s, v16.4s
    fmla    v24.4s, v30.4s, v20.4s
    fmul    v25.4s, v25.4s, v17.4s
    fmla    v25.4s, v18.4s, v21.4s
    fmaxnm  v24.4s, v24.4s, v28.4s
    fminnm  v24.4s, v24.4s, v29.4s
    fmaxnm  v25.4s, v25.4s, v28.4s
    fminnm  v25.4s, v25.4s, v29.4s
    fcvtzu  v24.4s, v24.4s
    fcvtzu  v25.4s, v25.4s
    uqxtn   v24.4h, v24.4s
    uqxtn2  v24.8h, v25.4s
    uqxtn   v24.8b, v24.8h
    bit     v6.8b, v24.8b, v31.8b

    // Channel A: clamp(oa * 255.0, 0, 255)
    fmul    v22.4s, v22.4s, v29.4s
    fmul    v23.4s, v23.4s, v29.4s
    fmaxnm  v22.4s, v22.4s, v28.4s
    fminnm  v22.4s, v22.4s, v29.4s
    fmaxnm  v23.4s, v23.4s, v28.4s
    fminnm  v23.4s, v23.4s, v29.4s
    fcvtzu  v22.4s, v22.4s
    fcvtzu  v23.4s, v23.4s
    uqxtn   v22.4h, v22.4s
    uqxtn2  v22.8h, v23.4s
    uqxtn   v22.8b, v22.8h
    bit     v7.8b, v22.8b, v31.8b

    st4     {v4.8b, v5.8b, v6.8b, v7.8b}, [x2], #32
    b       L_lc_dec8

L_lc_cutout8:
    uxtl    v20.8h, v7.8b
    uxtl2   v21.4s, v20.8h
    uxtl    v20.4s, v20.4h
    ucvtf   v20.4s, v20.4s
    ucvtf   v21.4s, v21.4s
    dup     v22.4s, v27.s[0]
    fsub    v23.4s, v22.4s, v16.4s
    fsub    v24.4s, v22.4s, v17.4s
    fmul    v20.4s, v20.4s, v23.4s
    fmul    v21.4s, v21.4s, v24.4s
    dup     v29.4s, v27.s[2]
    fmaxnm  v20.4s, v20.4s, v28.4s
    fminnm  v20.4s, v20.4s, v29.4s
    fmaxnm  v21.4s, v21.4s, v28.4s
    fminnm  v21.4s, v21.4s, v29.4s
    fcvtnu  v20.4s, v20.4s
    fcvtnu  v21.4s, v21.4s
    uqxtn   v20.4h, v20.4s
    uqxtn2  v20.8h, v21.4s
    uqxtn   v20.8b, v20.8h
    xtn     v31.4h, v18.4s
    xtn2    v31.8h, v19.4s
    xtn     v31.8b, v31.8h
    bit     v7.8b, v20.8b, v31.8b
    st4     {v4.8b, v5.8b, v6.8b, v7.8b}, [x2], #32
    b       L_lc_dec8

L_lc_skip8:
    cbz     x3, L_lc_next8_dst
    add     x3, x3, #8
L_lc_next8_dst:
    add     x2, x2, #32
L_lc_dec8:
    sub     w4, w4, #8
    cmp     w4, #8
    b.ge    L_lc_vec8

L_lc_tail:
    cmp     w4, #0
    b.le    L_lc_done

.p2align 4
L_lc_tail_loop:
    ldr     w6, [x1]
    str     wzr, [x1], #4
    lsr     w7, w6, #24
    cbz     w7, L_lc_tail_next

    ucvtf   s0, w7
    fmul    s0, s0, s26
    cbz     x3, L_lc_tail_nomask
    ldrb    w8, [x3]
    cbz     w8, L_lc_tail_next
    ucvtf   s1, w8
    fmul    s1, s1, v27.s[1]
    fmul    s0, s0, s1
L_lc_tail_nomask:
    cbnz    w5, L_lc_tail_cutout

    ldrb    w8, [x2, #3]
    ucvtf   s1, w8
    fmul    s1, s1, v27.s[1]
    dup     s2, v27.s[0]
    fsub    s2, s2, s0
    fmul    s1, s1, s2
    fadd    s2, s0, s1
    dup     s3, v27.s[3]
    fcmp    s2, s3
    b.le    L_lc_tail_next

    fdiv    s4, s0, s2
    fdiv    s5, s1, s2
    dup     s7, v27.s[2]

    and     w8, w6, #255
    ucvtf   s6, w8
    ldrb    w9, [x2, #0]
    ucvtf   s3, w9
    fmul    s6, s6, s4
    fmadd   s6, s3, s5, s6
    fmaxnm  s6, s6, s28
    fminnm  s6, s6, s7
    fcvtzu  w8, s6
    strb    w8, [x2, #0]

    ubfx    w8, w6, #8, #8
    ucvtf   s6, w8
    ldrb    w9, [x2, #1]
    ucvtf   s3, w9
    fmul    s6, s6, s4
    fmadd   s6, s3, s5, s6
    fmaxnm  s6, s6, s28
    fminnm  s6, s6, s7
    fcvtzu  w8, s6
    strb    w8, [x2, #1]

    ubfx    w8, w6, #16, #8
    ucvtf   s6, w8
    ldrb    w9, [x2, #2]
    ucvtf   s3, w9
    fmul    s6, s6, s4
    fmadd   s6, s3, s5, s6
    fmaxnm  s6, s6, s28
    fminnm  s6, s6, s7
    fcvtzu  w8, s6
    strb    w8, [x2, #2]

    fmul    s6, s2, s7
    fmaxnm  s6, s6, s28
    fminnm  s6, s6, s7
    fcvtzu  w8, s6
    strb    w8, [x2, #3]
    b       L_lc_tail_next

L_lc_tail_cutout:
    ldrb    w8, [x2, #3]
    ucvtf   s1, w8
    dup     s2, v27.s[0]
    fsub    s2, s2, s0
    fmul    s1, s1, s2
    dup     s7, v27.s[2]
    fmaxnm  s1, s1, s28
    fminnm  s1, s1, s7
    fcvtnu  w8, s1
    strb    w8, [x2, #3]

L_lc_tail_next:
    cbz     x3, L_lc_tail_nodmask
    add     x3, x3, #1
L_lc_tail_nodmask:
    add     x2, x2, #4
    subs    w4, w4, #1
    b.ne    L_lc_tail_loop

L_lc_done:
    ret
ASM_FUNC_END(shift_livery_composite_row_neon)

.p2align 4
L_liv_lane_lo:
    .float 0.0, 1.0, 2.0, 3.0
L_liv_lane_hi:
    .float 4.0, 5.0, 6.0, 7.0
L_liv_lane_i:
    .word 0, 1, 2, 3
L_liv_tri_consts:
    .float -0.6, 0.5, 1.0, 0.0
L_liv_comp_consts:
    .float 1.0, 0.00392156862745098, 255.0, 1.0e-5
L_liv_rgb_mask:
    .word 0x00FFFFFF
