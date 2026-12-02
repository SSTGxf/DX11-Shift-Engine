// Hand-written AArch64 NEON/FMA Loop-Blinn vector font rasterizer kernels
// for Apple Silicon (macOS arm64) and ARM64 Linux/Android.
// AAPCS64 ABI: x0 = params/dst, x1 = src, x2 = count.
// Leaf functions: use only caller-saved GPRs (x0..x15) and NEON (v0..v7, v16..v31)
// so zero callee-saved registers need spilling (and x18 is never touched).

#include "fh1data/arm64_asm_macros.inc"

// VFontTriParams byte offsets (verified via static_assert in vfont.cpp)
#define OFF_ACC      0
#define OFF_STRIDE   8
#define OFF_X0       12
#define OFF_X1       16
#define OFF_Y0       20
#define OFF_Y1       24
#define OFF_B1_START 28
#define OFF_DB1_DX   32
#define OFF_DB1_DY   36
#define OFF_B2_START 40
#define OFF_DB2_DX   44
#define OFF_DB2_DY   48
#define OFF_U_START  52
#define OFF_DUDX     56
#define OFF_DUDY     60
#define OFF_V_START  64
#define OFF_DVDX     68
#define OFF_DVDY     72
#define OFF_SIGN     76
#define OFF_SDUDX    80
#define OFF_SDUDY    84
#define OFF_SDVDX    88
#define OFF_SDVDY    92

// ---------------------------------------------------------------------------
// void shift_vfont_raster_tri_neon(const VFontTriParams* p)
//   x0 = p
// ---------------------------------------------------------------------------
ASM_FUNC_BEGIN(shift_vfont_raster_tri_neon)
    ldr     w1, [x0, #OFF_Y1]
    ldr     w2, [x0, #OFF_Y0]
    subs    w1, w1, w2
    b.lt    L_vf_done
    add     w1, w1, #1                      // w1 = num_rows

    ldr     w3, [x0, #OFF_X1]
    ldr     w4, [x0, #OFF_X0]
    subs    w3, w3, w4
    b.lt    L_vf_done
    add     w3, w3, #1                      // w3 = span_width

    // x5 = row_ptr = acc + (y0 * stride + x0) * 4; x7 = stride_bytes
    ldrsw   x7, [x0, #OFF_STRIDE]
    sxtw    x2, w2
    mul     x5, x2, x7
    sxtw    x4, w4
    add     x5, x5, x4
    ldr     x6, [x0, #OFF_ACC]
    add     x5, x6, x5, lsl #2
    lsl     x7, x7, #2                      // stride_bytes

    // Load constant vectors via PC-relative ldr (works on Mach-O & ELF)
    ldr     q0, L_vf_lane_f                 // [0.0, 1.0, 2.0, 3.0]
    fmov    v1.4s, #4.0

    // Initialize row-start 4-pixel vectors (v16..v19) and 4*dx steps (v24..v27)
    ldr     s2, [x0, #OFF_B1_START]
    dup     v16.4s, v2.s[0]
    ldr     s2, [x0, #OFF_DB1_DX]
    dup     v24.4s, v2.s[0]
    fmla    v16.4s, v24.4s, v0.4s           // b1_row = b1_start + [0..3]*db1_dx
    fmul    v24.4s, v24.4s, v1.4s           // 4 * db1_dx

    ldr     s2, [x0, #OFF_B2_START]
    dup     v17.4s, v2.s[0]
    ldr     s2, [x0, #OFF_DB2_DX]
    dup     v25.4s, v2.s[0]
    fmla    v17.4s, v25.4s, v0.4s           // b2_row
    fmul    v25.4s, v25.4s, v1.4s           // 4 * db2_dx

    ldr     s2, [x0, #OFF_U_START]
    dup     v18.4s, v2.s[0]
    ldr     s2, [x0, #OFF_DUDX]
    dup     v26.4s, v2.s[0]
    fmla    v18.4s, v26.4s, v0.4s           // u_row
    fmul    v26.4s, v26.4s, v1.4s           // 4 * dudx

    ldr     s2, [x0, #OFF_V_START]
    dup     v19.4s, v2.s[0]
    ldr     s2, [x0, #OFF_DVDX]
    dup     v27.4s, v2.s[0]
    fmla    v19.4s, v27.4s, v0.4s           // v_row
    fmul    v27.4s, v27.4s, v1.4s           // 4 * dvdx

    // Pack sign in v28.s[0], and [sdudx, sdudy, -sdvdx, -sdvdy] in v29
    ldr     s28, [x0, #OFF_SIGN]
    ldr     s2, [x0, #OFF_SDUDX]
    ins     v29.s[0], v2.s[0]
    ldr     s2, [x0, #OFF_SDUDY]
    ins     v29.s[1], v2.s[0]
    ldr     s2, [x0, #OFF_SDVDX]
    fneg    s2, s2
    ins     v29.s[2], v2.s[0]
    ldr     s2, [x0, #OFF_SDVDY]
    fneg    s2, s2
    ins     v29.s[3], v2.s[0]

    // Pack [db1_dy, db2_dy, dudy, dvdy] in v30
    ldr     s2, [x0, #OFF_DB1_DY]
    ins     v30.s[0], v2.s[0]
    ldr     s2, [x0, #OFF_DB2_DY]
    ins     v30.s[1], v2.s[0]
    ldr     s2, [x0, #OFF_DUDY]
    ins     v30.s[2], v2.s[0]
    ldr     s2, [x0, #OFF_DVDY]
    ins     v30.s[3], v2.s[0]

    // Load packed constants [-1e-5, 1.00001, 1e-12, 0.5] into v31
    ldr     q31, L_vf_consts

.p2align 4
L_vf_row_loop:
    mov     v20.16b, v16.16b                // b1
    mov     v21.16b, v17.16b                // b2
    mov     v22.16b, v18.16b                // u
    mov     v23.16b, v19.16b                // v
    mov     x6, x5                          // cur pixel ptr
    mov     w8, w3                          // rem pixels

.p2align 4
L_vf_x_loop:
    // Barycentric inclusion: b1 >= -1e-5 && b2 >= -1e-5 && (b1 + b2) <= 1.00001
    dup     v0.4s, v31.s[0]                 // -1e-5
    fcmge   v1.4s, v20.4s, v0.4s            // b1 >= eps
    fcmge   v2.4s, v21.4s, v0.4s            // b2 >= eps
    and     v1.16b, v1.16b, v2.16b
    fadd    v3.4s, v20.4s, v21.4s           // b1 + b2
    dup     v0.4s, v31.s[1]                 // 1.00001
    fcmge   v2.4s, v0.4s, v3.4s             // 1.00001 >= b1 + b2
    and     v1.16b, v1.16b, v2.16b          // v1 = tri_mask

    cmp     w8, #4
    b.ge    L_vf_full4
    dup     v0.4s, w8
    ldr     q2, L_vf_lane_i                 // [0, 1, 2, 3]
    cmgt    v0.4s, v0.4s, v2.4s             // rem > [0..3]
    and     v1.16b, v1.16b, v0.16b
L_vf_full4:
    umaxv   s0, v1.4s
    fmov    w9, s0
    cbz     w9, L_vf_next_x

    // ---- Loop-Blinn quadratic coverage (4 pixels in parallel) ----
    // g = sign * (u * u - v)
    fmul    v0.4s, v22.4s, v22.4s
    fsub    v0.4s, v0.4s, v23.4s
    fmul    v0.4s, v0.4s, v28.s[0]          // v0 = g

    // u2 = 2 * u; gx = -sdvdx + 2u * sdudx; gy = -sdvdy + 2u * sdudy
    fadd    v2.4s, v22.4s, v22.4s
    dup     v3.4s, v29.s[2]                 // -sdvdx
    fmla    v3.4s, v2.4s, v29.s[0]          // gx
    dup     v4.4s, v29.s[3]                 // -sdvdy
    fmla    v4.4s, v2.4s, v29.s[1]          // gy

    // len2 = gx*gx + gy*gy
    fmul    v3.4s, v3.4s, v3.4s
    fmla    v3.4s, v4.4s, v4.4s             // v3 = len2

    // Degenerate check: len2 < 1e-12
    dup     v5.4s, v31.s[2]                 // 1e-12
    fcmgt   v6.4s, v5.4s, v3.4s             // v6 = (len2 < 1e-12)
    fmax    v3.4s, v3.4s, v5.4s             // safe_len2

    // High-precision 1/sqrt(safe_len2) via frsqrte + 1 hardware frsqrts NR step
    frsqrte v4.4s, v3.4s                    // y0
    fmul    v5.4s, v4.4s, v4.4s             // y0^2
    frsqrts v5.4s, v3.4s, v5.4s             // (3 - safe_len2 * y0^2) / 2
    fmul    v4.4s, v4.4s, v5.4s             // v4 = inv_len (~23-bit IEEE!)

    // cov_smooth = clamp(0.5 - g * inv_len, 0.0, 1.0)
    dup     v2.4s, v31.s[3]                 // 0.5
    fmls    v2.4s, v0.4s, v4.4s             // 0.5 - g * inv_len
    movi    v3.4s, #0
    fmov    v5.4s, #1.0
    fmax    v2.4s, v2.4s, v3.4s
    fmin    v2.4s, v2.4s, v5.4s             // v2 = cov_smooth

    // cov_degen = (g < 0) ? 1.0 : 0.0
    fcmlt   v0.4s, v0.4s, #0.0
    and     v0.16b, v0.16b, v5.16b

    // c = (len2 < 1e-12) ? cov_degen : cov_smooth
    bsl     v6.16b, v0.16b, v2.16b          // v6 = c

    // Source-over blend into acc[x..x+3]: a_new = a + c * (1.0 - a)
    ldr     q3, [x6]
    fsub    v4.4s, v5.4s, v3.4s
    mov     v7.16b, v3.16b
    fmla    v7.4s, v6.4s, v4.4s
    bit     v3.16b, v7.16b, v1.16b          // write only active inside-tri lanes
    str     q3, [x6]

L_vf_next_x:
    add     x6, x6, #16
    fadd    v20.4s, v20.4s, v24.4s
    fadd    v21.4s, v21.4s, v25.4s
    fadd    v22.4s, v22.4s, v26.4s
    fadd    v23.4s, v23.4s, v27.4s
    subs    w8, w8, #4
    b.gt    L_vf_x_loop

    // Advance row-start vectors by dy
    dup     v0.4s, v30.s[0]
    fadd    v16.4s, v16.4s, v0.4s
    dup     v0.4s, v30.s[1]
    fadd    v17.4s, v17.4s, v0.4s
    dup     v0.4s, v30.s[2]
    fadd    v18.4s, v18.4s, v0.4s
    dup     v0.4s, v30.s[3]
    fadd    v19.4s, v19.4s, v0.4s

    add     x5, x5, x7
    subs    w1, w1, #1
    b.ne    L_vf_row_loop

L_vf_done:
    ret
ASM_FUNC_END(shift_vfont_raster_tri_neon)

// ---------------------------------------------------------------------------
// void shift_vfont_f32_to_u8_neon(uint8_t* dst, const float* src, size_t count)
//   x0 = dst, x1 = src, x2 = count
// Converts 16 floats/iter to uint8_t round(clamp(x, 0, 1) * 255) via fcvtnu + uqxtn.
// ---------------------------------------------------------------------------
ASM_FUNC_BEGIN(shift_vfont_f32_to_u8_neon)
    movi    v4.4s, #0
    ldr     s5, L_vf_255
    dup     v5.4s, v5.s[0]

    cmp     x2, #16
    b.lo    L_cvt_tail4

.p2align 4
L_cvt_loop16:
    ldp     q0, q1, [x1]
    ldp     q2, q3, [x1, #32]
    add     x1, x1, #64

    fmul    v0.4s, v0.4s, v5.4s
    fmul    v1.4s, v1.4s, v5.4s
    fmul    v2.4s, v2.4s, v5.4s
    fmul    v3.4s, v3.4s, v5.4s

    fmax    v0.4s, v0.4s, v4.4s
    fmax    v1.4s, v1.4s, v4.4s
    fmax    v2.4s, v2.4s, v4.4s
    fmax    v3.4s, v3.4s, v4.4s

    fmin    v0.4s, v0.4s, v5.4s
    fmin    v1.4s, v1.4s, v5.4s
    fmin    v2.4s, v2.4s, v5.4s
    fmin    v3.4s, v3.4s, v5.4s

    fcvtnu  v0.4s, v0.4s
    fcvtnu  v1.4s, v1.4s
    fcvtnu  v2.4s, v2.4s
    fcvtnu  v3.4s, v3.4s

    uqxtn   v0.4h, v0.4s
    uqxtn2  v0.8h, v1.4s
    uqxtn   v2.4h, v2.4s
    uqxtn2  v2.8h, v3.4s
    uqxtn   v0.8b, v0.8h
    uqxtn2  v0.16b, v2.8h

    str     q0, [x0], #16
    sub     x2, x2, #16
    cmp     x2, #16
    b.hs    L_cvt_loop16

L_cvt_tail4:
    cmp     x2, #4
    b.lo    L_cvt_tail1

.p2align 4
L_cvt_loop4:
    ldr     q0, [x1], #16
    fmul    v0.4s, v0.4s, v5.4s
    fmax    v0.4s, v0.4s, v4.4s
    fmin    v0.4s, v0.4s, v5.4s
    fcvtnu  v0.4s, v0.4s
    uqxtn   v0.4h, v0.4s
    uqxtn   v0.8b, v0.8h
    str     s0, [x0], #4
    sub     x2, x2, #4
    cmp     x2, #4
    b.hs    L_cvt_loop4

L_cvt_tail1:
    cbz     x2, L_cvt_done
L_cvt_loop1:
    ldr     s0, [x1], #4
    fmul    s0, s0, s5
    fmax    s0, s0, s4
    fmin    s0, s0, s5
    fcvtnu  w3, s0
    strb    w3, [x0], #1
    subs    x2, x2, #1
    b.ne    L_cvt_loop1

L_cvt_done:
    ret
ASM_FUNC_END(shift_vfont_f32_to_u8_neon)

// Literal pool in __TEXT,__text for 1-instruction PC-relative loads on Mach-O & ELF
.p2align 4
L_vf_lane_f:
    .float 0.0, 1.0, 2.0, 3.0
L_vf_lane_i:
    .word 0, 1, 2, 3
L_vf_consts:
    .float -1.0e-5, 1.00001, 1.0e-12, 0.5
L_vf_255:
    .float 255.0
