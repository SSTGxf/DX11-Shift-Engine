// Hand-written AArch64 NEON + FMA + FP16 3D spectator skeletal skinning
// and WorldVertex packing kernels tuned for Apple Silicon (M1-M4) & ARM64.
//
//   1. shift_skin_spectator_verts_neon :
//        Pure leaf function using 64-byte-aligned column-major bone matrices
//        (loaded in two `ldp q,q` instructions -> ZERO software gather!),
//        indexed-element NEON FMA, 1-cycle zero-weight fast skip for rigid
//        vertices, frsqrte+frsqrts normal renorm, single-vector RGBA8 tint,
//        and wide vector stores directly to 44-byte SpectatorVertex output.
//   2. shift_pack_spectator_world_verts_neon :
//        Pure leaf 2x-unrolled SpectatorVertex (44 B) -> WorldVertex (48 B)
//        packer using 128-bit ldr q + uzp1/zip2 + FP64 origin subtraction +
//        combined 8-byte snorm8 normal packing + hardware fcvtn IEEE-754
//        float16 uv2 packing + three 16-byte stores per 48-byte vertex.
//
// AAPCS64 ABI: x0 = params ptr. Never touches x18.

#include "fh1data/arm64_asm_macros.inc"

// ---- SpectatorSkinParams offsets ----
#define SS_AOS_VERTS  0    // bp_x slot holds 48-byte AoS vertex array on ARM64
#define SS_BONE_AOS   104  // bone_soa slot holds 64-byte column-major bones[24]
#define SS_OUT_VERTS  112
#define SS_COUNT      120
#define SS_SCALE      124
#define SS_DIFF_U     128
#define SS_DIFF_V     132
#define SS_INV_GRID   136
#define SS_LM_U       140
#define SS_LM_OFF_V   144
#define SS_DARK_R     148
#define SS_DARK_G     152
#define SS_DARK_B     156
#define SS_DLT_R      160
#define SS_DLT_G      164
#define SS_DLT_B      168

// ---- PackSpectatorParams offsets ----
#define PK_SRC        0
#define PK_DST        8
#define PK_COUNT      16
#define PK_OX         24
#define PK_OZ         32

// ===========================================================================
// void shift_skin_spectator_verts_neon(const SpectatorSkinParams* p)
//   x0 = p
// Pure leaf function (zero stack spills, uses only caller-saved registers).
//
// Input vertex record (48 B, 16-byte aligned):
//   +0..15  (q4): [bx, by, bz, h_base]
//   +16..31 (q5): [nx, ny, nz, u_clamp]
//   +32..47 (q6): [v_clamp, w0, w1, uint32(b0 | (b1 << 16))]
//
// Input bone matrix (64 B, 64-byte aligned, indexed by bone << 6):
//   +0..15  (q0): [r00, r10, r20, 0]
//   +16..31 (q1): [r01, r11, r21, 0]
//   +32..47 (q2): [r02, r12, r22, 0]
//   +48..63 (q3): [tx,  ty,  tz,  0]
// ===========================================================================
ASM_FUNC_BEGIN(shift_skin_spectator_verts_neon)
    ldr     w4,  [x0, #SS_COUNT]
    cbz     w4,  L_ss_done

    ldr     x1,  [x0, #SS_AOS_VERTS]        // x1 = packed 48-byte AoS verts
    ldr     x2,  [x0, #SS_BONE_AOS]         // x2 = 64-byte column-major bones
    ldr     x3,  [x0, #SS_OUT_VERTS]        // x3 = 44-byte SpectatorVertex*
    ldr     w10, [x0, #SS_LM_U]             // constant lm_u bits

    // Pin ALL per-spectator constants in caller-saved v22..v31!
    // v22 = [dark_r, dark_g, dark_b, 255.0]
    ldr     s0,  [x0, #SS_DARK_R]
    ldr     s1,  [x0, #SS_DARK_G]
    ldr     s2,  [x0, #SS_DARK_B]
    ldr     s3,  L_sp_255
    mov     v22.16b, v0.16b
    ins     v22.s[1], v1.s[0]
    ins     v22.s[2], v2.s[0]
    ins     v22.s[3], v3.s[0]

    // v23 = [dlt_r, dlt_g, dlt_b, 0.0]
    ldr     s0,  [x0, #SS_DLT_R]
    ldr     s1,  [x0, #SS_DLT_G]
    ldr     s2,  [x0, #SS_DLT_B]
    movi    v23.4s, #0
    ins     v23.s[0], v0.s[0]
    ins     v23.s[1], v1.s[0]
    ins     v23.s[2], v2.s[0]

    // v24 = [diff_u, diff_v, lm_off_v, 0.0]
    ldr     s0,  [x0, #SS_DIFF_U]
    ldr     s1,  [x0, #SS_DIFF_V]
    ldr     s2,  [x0, #SS_LM_OFF_V]
    movi    v24.4s, #0
    ins     v24.s[0], v0.s[0]
    ins     v24.s[1], v1.s[0]
    ins     v24.s[2], v2.s[0]

    // v25 = [inv_grid, inv_grid, inv_grid, inv_grid]
    ldr     s0,  [x0, #SS_INV_GRID]
    dup     v25.4s, v0.s[0]

    // v26 = [scale, 0.5, 0.14, 1.0]
    ldr     q26, L_sp_consts0
    ldr     s0,  [x0, #SS_SCALE]
    ins     v26.s[0], v0.s[0]

    // v27 = [0.04, 0.96, 1e-12, 0.0]
    ldr     q27, L_sp_consts1
    movi    v29.4s, #0                      // 0.0f vector
    dup     v30.4s, v22.s[3]                // 255.0f vector
    // Scalar lane constants in s28 / s31 for fast scalar clamps
    fmov    s28, #0.5
    fmov    s31, #1.0

.p2align 4
L_ss_loop:
    // Load all 12 floats of vertex (48 B) in 2 loads!
    ldp     q4, q5, [x1], #32               // q4=[bx,by,bz,h_base], q5=[nx,ny,nz,u_clamp]
    ldr     q6, [x1], #16                   // q6=[v_clamp,w0,w1,b0|(b1<<16)]

    // Extract packed bone indices and w1 test word
    umov    w5, v6.s[3]                     // b0 | (b1 << 16)
    umov    w8, v6.s[2]                     // float bits of w1 (0.0f == 0x00000000 for 1-bone!)
    and     x6, x5, #0xFFFF                 // x6 = b0

    // Load 64-byte bone0 matrix in TWO ldp q,q instructions!
    add     x7, x2, x6, lsl #6
    ldp     q0, q1, [x7, #0]                // col0, col1
    ldp     q2, q3, [x7, #32]               // col2, t

    // p0 = t + scale * (col0*bx + col1*by + col2*bz) -> v3
    fmul    v16.4s, v0.4s, v4.s[0]
    fmla    v16.4s, v1.4s, v4.s[1]
    fmla    v16.4s, v2.4s, v4.s[2]
    fmla    v3.4s, v16.4s, v26.s[0]         // v3 = [wx, wy, wz, 0]

    // n0 = col0*nx + col1*ny + col2*nz -> v7
    fmul    v7.4s, v0.4s, v5.s[0]
    fmla    v7.4s, v1.4s, v5.s[1]
    fmla    v7.4s, v2.4s, v5.s[2]           // v7 = [nx, ny, nz, 0]

    // Fast skip Bone 1 + normal renorm if 1-bone rigid (w1 == 0.0f)
    cbz     w8, L_ss_attrs

    // ---- Bone 1 blend + frsqrte/frsqrts normal renorm ----
    lsr     x6, x5, #16                     // x6 = b1
    add     x7, x2, x6, lsl #6
    ldp     q0, q1, [x7, #0]                // col0_1, col1_1
    ldp     q2, q17, [x7, #32]              // col2_1, t_1

    // p1 -> v17, blend into v3 = p0*w0 + p1*w1
    fmul    v16.4s, v0.4s, v4.s[0]
    fmla    v16.4s, v1.4s, v4.s[1]
    fmla    v16.4s, v2.4s, v4.s[2]
    fmla    v17.4s, v16.4s, v26.s[0]
    fmul    v3.4s, v3.4s, v6.s[1]
    fmla    v3.4s, v17.4s, v6.s[2]

    // n1 -> v16, blend into v7 = n0*w0 + n1*w1
    fmul    v16.4s, v0.4s, v5.s[0]
    fmla    v16.4s, v1.4s, v5.s[1]
    fmla    v16.4s, v2.4s, v5.s[2]
    fmul    v7.4s, v7.4s, v6.s[1]
    fmla    v7.4s, v16.4s, v6.s[2]

    // Fast normal renormalization (v7.s[3] == 0.0f identically!)
    fmul    v0.4s, v7.4s, v7.4s
    faddp   v0.4s, v0.4s, v0.4s
    faddp   s0, v0.2s                       // len2 = nx^2 + ny^2 + nz^2
    dup     s1, v27.s[2]                    // 1e-12
    fmaxnm  s0, s0, s1
    frsqrte s1, s0
    fmul    s2, s1, s1
    frsqrts s2, s0, s2
    fmul    s1, s1, s2                      // inv_len
    fmul    v7.4s, v7.4s, v1.s[0]

L_ss_attrs:
    // Store pos[0..2] (v3) and normal[0..2] (v7) via two overlapping 16-byte stores!
    // [x3+0..15] then [x3+12..27] -> zero overrun (max offset 27 < 44)!
    str     q3, [x3, #0]
    str     q7, [x3, #12]

    // ny = v7.s[1] -> compute h_norm and up_f in parallel
    dup     s0, v7.s[1]                     // s0 = ny
    // up_f = clamp(0.5 + 0.5 * ny, 0.0, 1.0)
    fmov    s1, s28                         // 0.5
    fmadd   s1, s0, s28, s1                 // 0.5 + 0.5 * ny
    fmaxnm  s1, s1, s29                     // >= 0.0
    fminnm  s1, s1, s31                     // <= 1.0

    // Single-vector crowd tint RGBA8: v16 = clamp(dark + dlt * up_f, 0, 255)
    mov     v16.16b, v22.16b
    fmla    v16.4s, v23.4s, v1.s[0]
    fmaxnm  v16.4s, v16.4s, v29.4s
    fminnm  v16.4s, v16.4s, v30.4s
    fcvtnu  v16.4s, v16.4s
    uqxtn   v16.4h, v16.4s
    uqxtn   v16.8b, v16.8h                  // s16 = packed RGBA8

    // h_norm = clamp(h_base - ny * 0.14, 0.04, 0.96)
    dup     s2, v4.s[3]                     // h_base
    dup     s17, v26.s[2]                   // 0.14
    fmsub   s2, s0, s17, s2                 // h_base - ny * 0.14
    dup     s17, v27.s[0]                   // 0.04
    dup     s18, v27.s[1]                   // 0.96
    fmaxnm  s2, s2, s17
    fminnm  s2, s2, s18                     // s2 = h_norm

    // Pack [u_clamp, v_clamp, h_norm, 0] -> compute [u, tv, lm_v] in ONE vector fmla!
    dup     v17.4s, v5.s[3]                 // lane 0 = u_clamp
    ins     v17.s[1], v6.s[0]               // lane 1 = v_clamp
    ins     v17.s[2], v2.s[0]               // lane 2 = h_norm
    mov     v18.16b, v24.16b
    fmla    v18.4s, v17.4s, v25.4s          // v18 = [u, tv, lm_v, 0]

    // Write uv[0..1], rgba, lm_u in ONE 16-byte store + lm_v in 1 scalar store!
    dup     s0, v18.s[2]                    // lm_v
    ins     v18.s[2], v16.s[0]              // rgba
    ins     v18.s[3], w10                   // lm_u
    str     q18, [x3, #24]
    str     s0,  [x3, #40]

    add     x3, x3, #44
    subs    w4, w4, #1
    b.ne    L_ss_loop

L_ss_done:
    ret
ASM_FUNC_END(shift_skin_spectator_verts_neon)


// ===========================================================================
// void shift_pack_spectator_world_verts_neon(const PackSpectatorParams* p)
//   x0 = p
// Pure leaf 2x-unrolled SpectatorVertex (44 B) -> WorldVertex (48 B) packer:
//   - 3 x 128-bit ldr q per vertex (zero scalar loads!)
//   - uzp1 extracts [pxA, pzA, pxB, pzB] in 1 cycle -> FP64 sub [ox, oz]
//   - Combined 8-byte snorm8 normal packing across both vertices
//   - zip2 + hardware fcvtn packs BOTH FP16 uv2 pairs in 2 instructions
//   - 3 x 16-byte stores (str q + stp + stp) per 48-byte WorldVertex!
// ===========================================================================
ASM_FUNC_BEGIN(shift_pack_spectator_world_verts_neon)
    ldr     x1, [x0, #PK_SRC]
    ldr     x2, [x0, #PK_DST]
    ldr     w3, [x0, #PK_COUNT]
    cbz     w3, L_pk_done

    // v28.2d = [ox, oz]
    ldr     d28, [x0, #PK_OX]
    ldr     d0,  [x0, #PK_OZ]
    ins     v28.d[1], v0.d[0]

    ldr     s29, L_sp_127
    dup     v29.4s, v29.s[0]                // [127, 127, 127, 127]
    ldr     s30, L_sp_neg127
    dup     v30.4s, v30.s[0]                // [-127, -127, -127, -127]
    ldr     q31, L_sp_xyz_mask              // [~0, ~0, ~0, 0]

    cmp     w3, #2
    b.lo    L_pk_tail

.p2align 4
L_pk_loop2:
    // Load 2 complete 44-byte SpectatorVertex structs in 6 wide 128-bit loads!
    // Vert A: q0=[px,py,pz,nx], q1=[nx,ny,nz,u0], q2=[v0,rgba,uv2x,uv2y]
    ldr     q0, [x1, #0]
    ldr     q1, [x1, #12]
    ldr     q2, [x1, #28]
    // Vert B: q3=[px,py,pz,nx], q4=[nx,ny,nz,u0], q5=[v0,rgba,uv2x,uv2y]
    ldr     q3, [x1, #44]
    ldr     q4, [x1, #56]
    ldr     q5, [x1, #72]

    // 1. FP64 origin subtraction for BOTH vertices' (px, pz)
    uzp1    v6.4s, v0.4s, v3.4s             // [pxA, pzA, pxB, pzB]
    fcvtl   v7.2d, v6.2s                    // double [pxA, pzA]
    fcvtl2  v16.2d, v6.4s                   // double [pxB, pzB]
    fsub    v7.2d, v7.2d, v28.2d
    fsub    v16.2d, v16.2d, v28.2d
    fcvtn   v6.2s, v7.2d
    fcvtn2  v6.4s, v16.2d                   // [rel_xA, rel_zA, rel_xB, rel_zB]

    // 2. Branchless snorm8 normal quantization for BOTH vertices together
    and     v1.16b, v1.16b, v31.16b         // [nxA, nyA, nzA, 0]
    and     v4.16b, v4.16b, v31.16b         // [nxB, nyB, nzB, 0]
    fmul    v1.4s, v1.4s, v29.4s
    fmul    v4.4s, v4.4s, v29.4s
    fmaxnm  v1.4s, v1.4s, v30.4s
    fmaxnm  v4.4s, v4.4s, v30.4s
    fminnm  v1.4s, v1.4s, v29.4s
    fminnm  v4.4s, v4.4s, v29.4s
    fcvtns  v1.4s, v1.4s
    fcvtns  v4.4s, v4.4s
    sqxtn   v1.4h, v1.4s
    sqxtn2  v1.8h, v4.4s
    sqxtn   v1.8b, v1.8h                    // v1.s[0] = nrmA_4b, v1.s[1] = nrmB_4b

    // 3. Hardware FP16 convert BOTH vertices' uv2 pairs in 2 instructions!
    zip2    v7.2d, v2.2d, v5.2d             // [uv2xA, uv2yA, uv2xB, uv2yB]
    fcvtn   v7.4h, v7.4s                    // v7.s[0] = fp16_uv2A, v7.s[1] = fp16_uv2B

    // 4. Write Vert A (48 B) in THREE 16-byte stores!
    ins     v0.s[0], v6.s[0]                // rel_xA
    ins     v0.s[2], v6.s[1]                // rel_zA
    ins     v0.s[3], v1.s[0]                // snorm8 nrmA
    str     q0, [x2, #0]                    // bytes  0..15

    ldr     x4, [x1, #24]                   // uv0A (8 B)
    stp     x4, xzr, [x2, #16]              // bytes 16..31 (uv0A + uv1A=0)

    umov    w4, v2.s[1]                     // rgbaA (zero-ext -> rgbaA + centre[0..1]=0)
    umov    w5, v7.s[0]                     // fp16_uv2A
    lsl     x5, x5, #32                     // [centre[2..3]=0, fp16_uv2A]
    stp     x4, x5, [x2, #32]               // bytes 32..47

    // 5. Write Vert B (48 B) in THREE 16-byte stores!
    ins     v3.s[0], v6.s[2]                // rel_xB
    ins     v3.s[2], v6.s[3]                // rel_zB
    ins     v3.s[3], v1.s[1]                // snorm8 nrmB
    str     q3, [x2, #48]                   // bytes 48..63

    ldr     x4, [x1, #68]                   // uv0B (8 B)
    stp     x4, xzr, [x2, #64]              // bytes 64..79

    umov    w4, v5.s[1]                     // rgbaB
    umov    w5, v7.s[1]                     // fp16_uv2B
    lsl     x5, x5, #32
    stp     x4, x5, [x2, #80]               // bytes 80..95

    add     x1, x1, #88
    add     x2, x2, #96
    sub     w3, w3, #2
    cmp     w3, #2
    b.hs    L_pk_loop2

L_pk_tail:
    cbz     w3, L_pk_done
    // 1 remaining vertex
    ldr     q0, [x1, #0]
    ldr     q1, [x1, #12]
    ldr     q2, [x1, #28]

    mov     s6, v0.s[0]
    ins     v6.s[1], v0.s[2]
    fcvtl   v7.2d, v6.2s
    fsub    v7.2d, v7.2d, v28.2d
    fcvtn   v6.2s, v7.2d

    and     v1.16b, v1.16b, v31.16b
    fmul    v1.4s, v1.4s, v29.4s
    fmaxnm  v1.4s, v1.4s, v30.4s
    fminnm  v1.4s, v1.4s, v29.4s
    fcvtns  v1.4s, v1.4s
    sqxtn   v1.4h, v1.4s
    sqxtn   v1.8b, v1.8h

    ext     v7.16b, v2.16b, v2.16b, #8      // move uv2x, uv2y to low 64 bits
    fcvtn   v7.4h, v7.4s

    ins     v0.s[0], v6.s[0]
    ins     v0.s[2], v6.s[1]
    ins     v0.s[3], v1.s[0]
    str     q0, [x2, #0]
    ldr     x4, [x1, #24]
    stp     x4, xzr, [x2, #16]
    umov    w4, v2.s[1]
    umov    w5, v7.s[0]
    lsl     x5, x5, #32
    stp     x4, x5, [x2, #32]

L_pk_done:
    ret
ASM_FUNC_END(shift_pack_spectator_world_verts_neon)

.p2align 4
L_sp_consts0:
    .float 1.0, 0.5, 0.14, 1.0
L_sp_consts1:
    .float 0.04, 0.96, 1.0e-12, 0.0
L_sp_xyz_mask:
    .word 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0
L_sp_255:
    .float 255.0
L_sp_127:
    .float 127.0
L_sp_neg127:
    .float -127.0
