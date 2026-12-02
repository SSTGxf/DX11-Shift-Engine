; Hand-written x86-64 AVX2 + FMA + F16C 3D spectator skeletal skinning and
; WorldVertex packing kernels for libs/world/src/world_anim.cpp and
; apps/carview/showroom_vfx.cpp.
;
;   1. shift_skin_spectator_verts_avx2 :
;        8-vertex AVX2+FMA 2-bone linear blend skinning with premultiplied
;        world*bone SoA matrices (L1-resident 1152 B table), fast skip when
;        all 8 lanes are single-bone rigid (a1 <= 0.004), fast vrsqrtps+NR
;        normal renormalization, crowd tinting, and lightmap UV calculation.
;   2. shift_pack_spectator_world_verts_avx2 :
;        4-vertex AVX2+F16C SpectatorVertex (44 B) -> WorldVertex (48 B)
;        packer with FP64 world-origin subtraction, branchless snorm8 normal
;        quantization, and hardware F16C vcvtps2ph for uv2.
;
; Microsoft x64 ABI: RCX = params ptr.
; Preserves callee-saved GPRs and XMM6..XMM15; executes vzeroupper before ret.

OPTION CASEMAP:NONE

; ---- SpectatorSkinParams offsets ----
SS_BP_X       EQU 0     ; const float* (padded to multiple of 8)
SS_BP_Y       EQU 8
SS_BP_Z       EQU 16
SS_NX         EQU 24
SS_NY         EQU 32
SS_NZ         EQU 40
SS_U_CLAMP    EQU 48
SS_V_CLAMP    EQU 56
SS_H_BASE     EQU 64
SS_W0         EQU 72
SS_W1         EQU 80
SS_B0         EQU 88    ; const uint32_t* (bone index 0..23)
SS_B1         EQU 96    ; const uint32_t*
SS_BONE_SOA   EQU 104   ; const float* (12 rows x 24 floats, row stride = 96 B)
SS_OUT_VERTS  EQU 112   ; SpectatorVertex* (44 B stride)
SS_COUNT      EQU 120   ; uint32_t vertex count
SS_SCALE      EQU 124   ; float scale
SS_DIFF_U     EQU 128   ; float diff_off[0]
SS_DIFF_V     EQU 132   ; float diff_off[1]
SS_INV_GRID   EQU 136   ; float inv_grid
SS_LM_U       EQU 140   ; float lm_u
SS_LM_OFF_V   EQU 144   ; float lm_off[1]
SS_DARK_R     EQU 148
SS_DARK_G     EQU 152
SS_DARK_B     EQU 156
SS_DLT_R      EQU 160   ; tint_light[0] - tint_dark[0]
SS_DLT_G      EQU 164
SS_DLT_B      EQU 168

; Bone SoA row byte offsets (24 floats = 96 B per row)
B_R00         EQU 0
B_R01         EQU 96
B_R02         EQU 192
B_R10         EQU 288
B_R11         EQU 384
B_R12         EQU 480
B_R20         EQU 576
B_R21         EQU 672
B_R22         EQU 768
B_TX          EQU 864
B_TY          EQU 960
B_TZ          EQU 1056

; Stack layout for shift_skin_spectator_verts_avx2 (aligned 16 B after 6 pushes):
;   [rsp +   0 .. 159] : xmm6..xmm15 (160 B)
;   [rsp + 160 .. 191] : wx[8]   (32 B)
;   [rsp + 192 .. 223] : wy[8]   (32 B)
;   [rsp + 224 .. 255] : wz[8]   (32 B)
;   [rsp + 256 .. 287] : nx[8]   (32 B)
;   [rsp + 288 .. 319] : ny[8]   (32 B)
;   [rsp + 320 .. 351] : nz[8]   (32 B)
;   [rsp + 352 .. 383] : u[8]    (32 B)
;   [rsp + 384 .. 415] : v[8]    (32 B)
;   [rsp + 416 .. 447] : rgba[8] (32 B, packed u32 RGBA8)
;   [rsp + 448 .. 479] : lmv[8]  (32 B)
;   [rsp + 480 .. 487] : pad (8 B) -> 488 + 48 (6 pushes) + 8 (ret) = 544; 544 % 16 == 0!
SS_STK_SIZE   EQU 488
ST_WX         EQU 160
ST_WY         EQU 192
ST_WZ         EQU 224
ST_NX         EQU 256
ST_NY         EQU 288
ST_NZ         EQU 320
ST_U          EQU 352
ST_V          EQU 384
ST_RGBA       EQU 416
ST_LMV        EQU 448

; ---- PackSpectatorParams offsets ----
PK_SRC        EQU 0     ; const SpectatorVertex* (44 B stride)
PK_DST        EQU 8     ; WorldVertex* (48 B stride)
PK_COUNT      EQU 16    ; uint32_t count
PK_OX         EQU 24    ; double world_origin_x
PK_OZ         EQU 32    ; double world_origin_z

PK_STK_SIZE   EQU 104   ; 6 * 16 B (xmm6..xmm11) + 8 B pad = 104; 104 + 16 (2 pushes) + 8 = 128!

_RDATA SEGMENT READONLY ALIGN(32)
ALIGN 32
kSpecW1Eps    REAL4 0.004
kSpecLen2Eps  REAL4 1.0e-12
kSpecHalf     REAL4 0.5
kSpecOne      REAL4 1.0
kSpecOnePt5   REAL4 1.5
kSpecZero     REAL4 0.0
kSpecLmTilt   REAL4 0.14
kSpecLmMin    REAL4 0.04
kSpecLmMax    REAL4 0.96
kSpec255F     REAL4 255.0
kSpec127F     REAL4 127.0
kSpecNeg127F  REAL4 -127.0
kSpecAlphaFF  DWORD 8 DUP (0FF000000h)
kSpecMaskFF   DWORD 8 DUP (000000FFh)
_RDATA ENDS

.code

; ===========================================================================
; void shift_skin_spectator_verts_avx2(const SpectatorSkinParams* p)
;   RCX = p
; ===========================================================================
ALIGN 16
shift_skin_spectator_verts_avx2 PROC FRAME
    push    rbx
    .pushreg rbx
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    push    r12
    .pushreg r12
    push    r13
    .pushreg r13
    push    r14
    .pushreg r14
    sub     rsp, SS_STK_SIZE
    .allocstack SS_STK_SIZE
    vmovdqa xmmword ptr [rsp +   0], xmm6
    .savexmm128 xmm6, 0
    vmovdqa xmmword ptr [rsp +  16], xmm7
    .savexmm128 xmm7, 16
    vmovdqa xmmword ptr [rsp +  32], xmm8
    .savexmm128 xmm8, 32
    vmovdqa xmmword ptr [rsp +  48], xmm9
    .savexmm128 xmm9, 48
    vmovdqa xmmword ptr [rsp +  64], xmm10
    .savexmm128 xmm10, 64
    vmovdqa xmmword ptr [rsp +  80], xmm11
    .savexmm128 xmm11, 80
    vmovdqa xmmword ptr [rsp +  96], xmm12
    .savexmm128 xmm12, 96
    vmovdqa xmmword ptr [rsp + 112], xmm13
    .savexmm128 xmm13, 112
    vmovdqa xmmword ptr [rsp + 128], xmm14
    .savexmm128 xmm14, 128
    vmovdqa xmmword ptr [rsp + 144], xmm15
    .savexmm128 xmm15, 144
    .endprolog

    mov     rbx, rcx
    mov     r12d, dword ptr [rbx + SS_COUNT]
    test    r12d, r12d
    jz      ss_done

    mov     rsi, qword ptr [rbx + SS_BONE_SOA]
    mov     rdi, qword ptr [rbx + SS_OUT_VERTS]
    xor     r13, r13                        ; r13 = vertex byte offset (idx * 4)

ALIGN 16
ss_chunk8:
    ; Load 8 vertex positions (bp_x/y/z) and normals (nx/ny/nz) into ymm8..ymm13
    mov     rax, qword ptr [rbx + SS_BP_X]
    vmovups ymm8,  ymmword ptr [rax + r13]
    mov     rax, qword ptr [rbx + SS_BP_Y]
    vmovups ymm9,  ymmword ptr [rax + r13]
    mov     rax, qword ptr [rbx + SS_BP_Z]
    vmovups ymm10, ymmword ptr [rax + r13]
    mov     rax, qword ptr [rbx + SS_NX]
    vmovups ymm11, ymmword ptr [rax + r13]
    mov     rax, qword ptr [rbx + SS_NY]
    vmovups ymm12, ymmword ptr [rax + r13]
    mov     rax, qword ptr [rbx + SS_NZ]
    vmovups ymm13, ymmword ptr [rax + r13]

    ; Load bone0 indices into ymm14
    mov     rax, qword ptr [rbx + SS_B0]
    vmovdqu ymm14, ymmword ptr [rax + r13]
    vbroadcastss ymm15, dword ptr [rbx + SS_SCALE]

    ; ---- Bone 0 transform (row X, Y, Z) -> store into ST_WX..ST_NZ ----
    ; Row 0: r00, r01, r02, tx
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm0, dword ptr [rsi + B_R00 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm1, dword ptr [rsi + B_R01 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm2, dword ptr [rsi + B_R02 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm3, dword ptr [rsi + B_TX  + ymm14*4], ymm7
    ; p0.x = (r00*bpx + r01*bpy + r02*bpz) * scale + tx
    vmulps  ymm4, ymm0, ymm8
    vfmadd231ps ymm4, ymm1, ymm9
    vfmadd231ps ymm4, ymm2, ymm10
    vfmadd213ps ymm4, ymm15, ymm3
    vmovups ymmword ptr [rsp + ST_WX], ymm4
    ; n0.x = r00*nx + r01*ny + r02*nz
    vmulps  ymm5, ymm0, ymm11
    vfmadd231ps ymm5, ymm1, ymm12
    vfmadd231ps ymm5, ymm2, ymm13
    vmovups ymmword ptr [rsp + ST_NX], ymm5

    ; Row 1: r10, r11, r12, ty
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm0, dword ptr [rsi + B_R10 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm1, dword ptr [rsi + B_R11 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm2, dword ptr [rsi + B_R12 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm3, dword ptr [rsi + B_TY  + ymm14*4], ymm7
    vmulps  ymm4, ymm0, ymm8
    vfmadd231ps ymm4, ymm1, ymm9
    vfmadd231ps ymm4, ymm2, ymm10
    vfmadd213ps ymm4, ymm15, ymm3
    vmovups ymmword ptr [rsp + ST_WY], ymm4
    vmulps  ymm5, ymm0, ymm11
    vfmadd231ps ymm5, ymm1, ymm12
    vfmadd231ps ymm5, ymm2, ymm13
    vmovups ymmword ptr [rsp + ST_NY], ymm5

    ; Row 2: r20, r21, r22, tz
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm0, dword ptr [rsi + B_R20 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm1, dword ptr [rsi + B_R21 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm2, dword ptr [rsi + B_R22 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm3, dword ptr [rsi + B_TZ  + ymm14*4], ymm7
    vmulps  ymm4, ymm0, ymm8
    vfmadd231ps ymm4, ymm1, ymm9
    vfmadd231ps ymm4, ymm2, ymm10
    vfmadd213ps ymm4, ymm15, ymm3
    vmovups ymmword ptr [rsp + ST_WZ], ymm4
    vmulps  ymm5, ymm0, ymm11
    vfmadd231ps ymm5, ymm1, ymm12
    vfmadd231ps ymm5, ymm2, ymm13
    vmovups ymmword ptr [rsp + ST_NZ], ymm5

    ; ---- Check if ANY of the 8 vertices needs 2-bone blend (w1 > 0.004f) ----
    mov     rax, qword ptr [rbx + SS_W1]
    vmovups ymm6, ymmword ptr [rax + r13]   ; ymm6 = a1
    vbroadcastss ymm0, dword ptr [kSpecW1Eps]
    vcmpps  ymm0, ymm6, ymm0, 14            ; _CMP_GT_OS: a1 > 0.004
    vmovmskps eax, ymm0
    test    eax, eax
    jz      ss_finish_attrs                 ; 100% rigid 1-bone chunk -> skip bone1 & renorm!

    ; ---- Bone 1 blend & fast vrsqrtps+NR normal renormalization ----
    mov     rax, qword ptr [rbx + SS_B1]
    vmovdqu ymm14, ymmword ptr [rax + r13]  ; bone1 indices
    mov     rax, qword ptr [rbx + SS_W0]
    vmovups ymm5, ymmword ptr [rax + r13]   ; a0 (temporary reload per row below)

    ; Row 0 blend (X)
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm0, dword ptr [rsi + B_R00 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm1, dword ptr [rsi + B_R01 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm2, dword ptr [rsi + B_R02 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm3, dword ptr [rsi + B_TX  + ymm14*4], ymm7
    vmulps  ymm4, ymm0, ymm8
    vfmadd231ps ymm4, ymm1, ymm9
    vfmadd231ps ymm4, ymm2, ymm10
    vfmadd213ps ymm4, ymm15, ymm3           ; p1.x
    vmulps  ymm4, ymm4, ymm6                ; p1.x * a1
    vfmadd231ps ymm4, ymm5, ymmword ptr [rsp + ST_WX] ; p0.x*a0 + p1.x*a1
    vmovups ymmword ptr [rsp + ST_WX], ymm4
    vmulps  ymm4, ymm0, ymm11
    vfmadd231ps ymm4, ymm1, ymm12
    vfmadd231ps ymm4, ymm2, ymm13           ; n1.x
    vmulps  ymm4, ymm4, ymm6
    vfmadd231ps ymm4, ymm5, ymmword ptr [rsp + ST_NX]
    vmovups ymmword ptr [rsp + ST_NX], ymm4

    ; Row 1 blend (Y)
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm0, dword ptr [rsi + B_R10 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm1, dword ptr [rsi + B_R11 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm2, dword ptr [rsi + B_R12 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm3, dword ptr [rsi + B_TY  + ymm14*4], ymm7
    vmulps  ymm4, ymm0, ymm8
    vfmadd231ps ymm4, ymm1, ymm9
    vfmadd231ps ymm4, ymm2, ymm10
    vfmadd213ps ymm4, ymm15, ymm3           ; p1.y
    vmulps  ymm4, ymm4, ymm6
    vfmadd231ps ymm4, ymm5, ymmword ptr [rsp + ST_WY]
    vmovups ymmword ptr [rsp + ST_WY], ymm4
    vmulps  ymm4, ymm0, ymm11
    vfmadd231ps ymm4, ymm1, ymm12
    vfmadd231ps ymm4, ymm2, ymm13           ; n1.y
    vmulps  ymm4, ymm4, ymm6
    vfmadd231ps ymm4, ymm5, ymmword ptr [rsp + ST_NY]
    vmovups ymmword ptr [rsp + ST_NY], ymm4

    ; Row 2 blend (Z)
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm0, dword ptr [rsi + B_R20 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm1, dword ptr [rsi + B_R21 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm2, dword ptr [rsi + B_R22 + ymm14*4], ymm7
    vpcmpeqd ymm7, ymm7, ymm7
    vgatherdps ymm3, dword ptr [rsi + B_TZ  + ymm14*4], ymm7
    vmulps  ymm4, ymm0, ymm8
    vfmadd231ps ymm4, ymm1, ymm9
    vfmadd231ps ymm4, ymm2, ymm10
    vfmadd213ps ymm4, ymm15, ymm3           ; p1.z
    vmulps  ymm4, ymm4, ymm6
    vfmadd231ps ymm4, ymm5, ymmword ptr [rsp + ST_WZ]
    vmovups ymmword ptr [rsp + ST_WZ], ymm4
    vmulps  ymm4, ymm0, ymm11
    vfmadd231ps ymm4, ymm1, ymm12
    vfmadd231ps ymm4, ymm2, ymm13           ; n1.z
    vmulps  ymm4, ymm4, ymm6
    vfmadd231ps ymm4, ymm5, ymmword ptr [rsp + ST_NZ]
    vmovups ymmword ptr [rsp + ST_NZ], ymm4

    ; Renormalize blended normals via vrsqrtps + 1 Newton-Raphson FMA step
    vmovups ymm0, ymmword ptr [rsp + ST_NX]
    vmovups ymm1, ymmword ptr [rsp + ST_NY]
    vmovups ymm2, ymmword ptr [rsp + ST_NZ]
    vmulps  ymm3, ymm0, ymm0
    vfmadd231ps ymm3, ymm1, ymm1
    vfmadd231ps ymm3, ymm2, ymm2            ; len2
    vbroadcastss ymm4, dword ptr [kSpecLen2Eps]
    vmaxps  ymm3, ymm3, ymm4                ; safe_len2
    vrsqrtps ymm4, ymm3                     ; y0
    vmulps  ymm5, ymm4, ymm4
    vbroadcastss ymm6, dword ptr [kSpecHalf]
    vmulps  ymm3, ymm3, ymm6
    vbroadcastss ymm7, dword ptr [kSpecOnePt5]
    vfnmadd231ps ymm7, ymm3, ymm5
    vmulps  ymm4, ymm4, ymm7                ; inv_len
    vmulps  ymm0, ymm0, ymm4
    vmulps  ymm1, ymm1, ymm4
    vmulps  ymm2, ymm2, ymm4
    vmovups ymmword ptr [rsp + ST_NX], ymm0
    vmovups ymmword ptr [rsp + ST_NY], ymm1
    vmovups ymmword ptr [rsp + ST_NZ], ymm2

ss_finish_attrs:
    ; Compute diffuse UV: u = diff_u + u_clamp * inv_grid, v = diff_v + v_clamp * inv_grid
    vbroadcastss ymm5, dword ptr [rbx + SS_INV_GRID]
    mov     rax, qword ptr [rbx + SS_U_CLAMP]
    vmovups ymm0, ymmword ptr [rax + r13]
    vbroadcastss ymm1, dword ptr [rbx + SS_DIFF_U]
    vfmadd213ps ymm0, ymm5, ymm1
    vmovups ymmword ptr [rsp + ST_U], ymm0

    mov     rax, qword ptr [rbx + SS_V_CLAMP]
    vmovups ymm0, ymmword ptr [rax + r13]
    vbroadcastss ymm1, dword ptr [rbx + SS_DIFF_V]
    vfmadd213ps ymm0, ymm5, ymm1
    vmovups ymmword ptr [rsp + ST_V], ymm0

    ; Compute lightmap V: h_norm = clamp(h_base - ny * 0.14, 0.04, 0.96); lm_v = lm_off_v + h_norm * inv_grid
    vmovups ymm6, ymmword ptr [rsp + ST_NY] ; ny
    mov     rax, qword ptr [rbx + SS_H_BASE]
    vmovups ymm0, ymmword ptr [rax + r13]
    vbroadcastss ymm1, dword ptr [kSpecLmTilt]
    vfnmadd231ps ymm0, ymm6, ymm1           ; h_base - ny * 0.14
    vbroadcastss ymm1, dword ptr [kSpecLmMin]
    vbroadcastss ymm2, dword ptr [kSpecLmMax]
    vmaxps  ymm0, ymm0, ymm1
    vminps  ymm0, ymm0, ymm2
    vbroadcastss ymm1, dword ptr [rbx + SS_LM_OFF_V]
    vfmadd213ps ymm0, ymm5, ymm1
    vmovups ymmword ptr [rsp + ST_LMV], ymm0

    ; Compute eval_crowd_tint(ny) in 8-wide AVX2 (zero std::lround!):
    ;   up_f = clamp(0.5 + 0.5 * ny, 0.0, 1.0)
    ;   ch   = clamp(round(dark + dlt * up_f), 0, 255)
    vbroadcastss ymm1, dword ptr [kSpecHalf]
    vmovaps ymm0, ymm1
    vfmadd231ps ymm0, ymm6, ymm1            ; 0.5 + 0.5 * ny
    vxorps  ymm2, ymm2, ymm2                ; 0.0
    vbroadcastss ymm3, dword ptr [kSpecOne] ; 1.0
    vmaxps  ymm0, ymm0, ymm2
    vminps  ymm0, ymm0, ymm3                ; ymm0 = up_f
    vbroadcastss ymm4, dword ptr [kSpec255F]

    ; R
    vbroadcastss ymm1, dword ptr [rbx + SS_DLT_R]
    vbroadcastss ymm3, dword ptr [rbx + SS_DARK_R]
    vfmadd213ps ymm1, ymm0, ymm3
    vmaxps  ymm1, ymm1, ymm2
    vminps  ymm1, ymm1, ymm4
    vcvtps2dq ymm5, ymm1                    ; R in bits 0..7

    ; G
    vbroadcastss ymm1, dword ptr [rbx + SS_DLT_G]
    vbroadcastss ymm3, dword ptr [rbx + SS_DARK_G]
    vfmadd213ps ymm1, ymm0, ymm3
    vmaxps  ymm1, ymm1, ymm2
    vminps  ymm1, ymm1, ymm4
    vcvtps2dq ymm1, ymm1
    vpslld  ymm1, ymm1, 8
    vpor    ymm5, ymm5, ymm1

    ; B
    vbroadcastss ymm1, dword ptr [rbx + SS_DLT_B]
    vbroadcastss ymm3, dword ptr [rbx + SS_DARK_B]
    vfmadd213ps ymm1, ymm0, ymm3
    vmaxps  ymm1, ymm1, ymm2
    vminps  ymm1, ymm1, ymm4
    vcvtps2dq ymm1, ymm1
    vpslld  ymm1, ymm1, 16
    vpor    ymm5, ymm5, ymm1
    vpor    ymm5, ymm5, ymmword ptr [kSpecAlphaFF] ; A = 255
    vmovdqu ymmword ptr [rsp + ST_RGBA], ymm5

    ; Scatter up to 8 SpectatorVertex structs (44 B each) into out_verts
    mov     r14d, 8
    cmp     r12d, 8
    cmovb   r14d, r12d                      ; lanes = min(8, rem)
    xor     ecx, ecx
    mov     r8d, dword ptr [rbx + SS_LM_U]  ; constant lm_u dword

ALIGN 16
ss_store_loop:
    mov     eax, dword ptr [rsp + ST_WX   + rcx*4]
    mov     dword ptr [rdi + 0],  eax
    mov     eax, dword ptr [rsp + ST_WY   + rcx*4]
    mov     dword ptr [rdi + 4],  eax
    mov     eax, dword ptr [rsp + ST_WZ   + rcx*4]
    mov     dword ptr [rdi + 8],  eax
    mov     eax, dword ptr [rsp + ST_NX   + rcx*4]
    mov     dword ptr [rdi + 12], eax
    mov     eax, dword ptr [rsp + ST_NY   + rcx*4]
    mov     dword ptr [rdi + 16], eax
    mov     eax, dword ptr [rsp + ST_NZ   + rcx*4]
    mov     dword ptr [rdi + 20], eax
    mov     eax, dword ptr [rsp + ST_U    + rcx*4]
    mov     dword ptr [rdi + 24], eax
    mov     eax, dword ptr [rsp + ST_V    + rcx*4]
    mov     dword ptr [rdi + 28], eax
    mov     eax, dword ptr [rsp + ST_RGBA + rcx*4]
    mov     dword ptr [rdi + 32], eax
    mov     dword ptr [rdi + 36], r8d       ; uv2[0] = lm_u
    mov     eax, dword ptr [rsp + ST_LMV  + rcx*4]
    mov     dword ptr [rdi + 40], eax       ; uv2[1] = lm_v
    add     rdi, 44
    inc     ecx
    cmp     ecx, r14d
    jl      ss_store_loop

    add     r13, 32                         ; +8 floats
    sub     r12d, r14d
    jnz     ss_chunk8

ss_done:
    vzeroupper
    vmovdqa xmm6,  xmmword ptr [rsp +   0]
    vmovdqa xmm7,  xmmword ptr [rsp +  16]
    vmovdqa xmm8,  xmmword ptr [rsp +  32]
    vmovdqa xmm9,  xmmword ptr [rsp +  48]
    vmovdqa xmm10, xmmword ptr [rsp +  64]
    vmovdqa xmm11, xmmword ptr [rsp +  80]
    vmovdqa xmm12, xmmword ptr [rsp +  96]
    vmovdqa xmm13, xmmword ptr [rsp + 112]
    vmovdqa xmm14, xmmword ptr [rsp + 128]
    vmovdqa xmm15, xmmword ptr [rsp + 144]
    add     rsp, SS_STK_SIZE
    pop     r14
    pop     r13
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
shift_skin_spectator_verts_avx2 ENDP


; ===========================================================================
; void shift_pack_spectator_world_verts_avx2(const PackSpectatorParams* p)
;   RCX = p
; Packs SpectatorVertex (44 B) -> WorldVertex (48 B) using AVX2 FP64 origin
; subtraction, branchless snorm8 normal quantization, and hardware F16C
; vcvtps2ph (8 half-floats per 4-vertex iteration!).
; ===========================================================================
ALIGN 16
shift_pack_spectator_world_verts_avx2 PROC FRAME
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    sub     rsp, PK_STK_SIZE
    .allocstack PK_STK_SIZE
    vmovdqa xmmword ptr [rsp +  0], xmm6
    .savexmm128 xmm6, 0
    vmovdqa xmmword ptr [rsp + 16], xmm7
    .savexmm128 xmm7, 16
    vmovdqa xmmword ptr [rsp + 32], xmm8
    .savexmm128 xmm8, 32
    vmovdqa xmmword ptr [rsp + 48], xmm9
    .savexmm128 xmm9, 48
    vmovdqa xmmword ptr [rsp + 64], xmm10
    .savexmm128 xmm10, 64
    vmovdqa xmmword ptr [rsp + 80], xmm11
    .savexmm128 xmm11, 80
    .endprolog

    mov     rsi, qword ptr [rcx + PK_SRC]
    mov     rdi, qword ptr [rcx + PK_DST]
    mov     edx, dword ptr [rcx + PK_COUNT]
    test    edx, edx
    jz      pk_done

    vbroadcastsd ymm8, qword ptr [rcx + PK_OX]
    vbroadcastsd ymm9, qword ptr [rcx + PK_OZ]
    vbroadcastss xmm10, dword ptr [kSpec127F]
    vbroadcastss xmm11, dword ptr [kSpecNeg127F]
    xor     r8, r8                          ; 0 for uv1 & centre zeroing

    cmp     edx, 4
    jb      pk_tail

ALIGN 16
pk_loop4:
    ; 1. Subtract double world origin from pos.x and pos.z for 4 vertices in parallel
    vmovss  xmm0, dword ptr [rsi +   0]     ; v0.x
    vinsertps xmm0, xmm0, dword ptr [rsi +  44], 10h
    vinsertps xmm0, xmm0, dword ptr [rsi +  88], 20h
    vinsertps xmm0, xmm0, dword ptr [rsi + 132], 30h
    vcvtps2pd ymm0, xmm0
    vsubpd  ymm0, ymm0, ymm8
    vcvtpd2ps xmm0, ymm0                    ; rel_x[0..3]

    vmovss  xmm1, dword ptr [rsi +   8]     ; v0.z
    vinsertps xmm1, xmm1, dword ptr [rsi +  52], 10h
    vinsertps xmm1, xmm1, dword ptr [rsi +  96], 20h
    vinsertps xmm1, xmm1, dword ptr [rsi + 140], 30h
    vcvtps2pd ymm1, xmm1
    vsubpd  ymm1, ymm1, ymm9
    vcvtpd2ps xmm1, ymm1                    ; rel_z[0..3]

    ; 2. Hardware F16C convert ALL 8 uv2 floats (4 vertices x 2 floats) in ONE instruction!
    vmovlps xmm2, xmm2, qword ptr [rsi +  36] ; v0.uv2
    vmovhps xmm2, xmm2, qword ptr [rsi +  80] ; v1.uv2
    vmovlps xmm3, xmm3, qword ptr [rsi + 124] ; v2.uv2
    vmovhps xmm3, xmm3, qword ptr [rsi + 168] ; v3.uv2
    vinsertf128 ymm2, ymm2, xmm3, 1         ; 8 floats = [v0.uv2, v1.uv2, v2.uv2, v3.uv2]
    vcvtps2ph xmm2, ymm2, 0                 ; 8 half-floats (16 B, ties-to-even)!

    ; 3. Quantize 4 x 3D normals to packed int8x4 (w = 0)
    ; v0.normal
    vmovlps xmm4, xmm4, qword ptr [rsi + 12]
    vinsertps xmm4, xmm4, dword ptr [rsi + 20], 28h ; [nx, ny, nz, 0]
    vmulps  xmm4, xmm4, xmm10
    vmaxps  xmm4, xmm4, xmm11
    vminps  xmm4, xmm4, xmm10
    vcvtps2dq xmm4, xmm4
    vpackssdw xmm4, xmm4, xmm4
    vpacksswb xmm4, xmm4, xmm4              ; lane0 dword = packed snorm8[4]

    ; v1.normal
    vmovlps xmm5, xmm5, qword ptr [rsi + 56]
    vinsertps xmm5, xmm5, dword ptr [rsi + 64], 28h
    vmulps  xmm5, xmm5, xmm10
    vmaxps  xmm5, xmm5, xmm11
    vminps  xmm5, xmm5, xmm10
    vcvtps2dq xmm5, xmm5
    vpackssdw xmm5, xmm5, xmm5
    vpacksswb xmm5, xmm5, xmm5

    ; v2.normal
    vmovlps xmm6, xmm6, qword ptr [rsi + 100]
    vinsertps xmm6, xmm6, dword ptr [rsi + 108], 28h
    vmulps  xmm6, xmm6, xmm10
    vmaxps  xmm6, xmm6, xmm11
    vminps  xmm6, xmm6, xmm10
    vcvtps2dq xmm6, xmm6
    vpackssdw xmm6, xmm6, xmm6
    vpacksswb xmm6, xmm6, xmm6

    ; v3.normal
    vmovlps xmm7, xmm7, qword ptr [rsi + 144]
    vinsertps xmm7, xmm7, dword ptr [rsi + 152], 28h
    vmulps  xmm7, xmm7, xmm10
    vmaxps  xmm7, xmm7, xmm11
    vminps  xmm7, xmm7, xmm10
    vcvtps2dq xmm7, xmm7
    vpackssdw xmm7, xmm7, xmm7
    vpacksswb xmm7, xmm7, xmm7

    ; Write 4 WorldVertex structs (48 B each = 192 B total)
    ; Vertex 0
    vmovss     dword ptr [rdi +   0], xmm0
    mov        eax, dword ptr [rsi +   4]
    mov        dword ptr [rdi +   4], eax
    vmovss     dword ptr [rdi +   8], xmm1
    vmovd      dword ptr [rdi +  12], xmm4
    mov        rax, qword ptr [rsi +  24]
    mov        qword ptr [rdi +  16], rax   ; uv0
    mov        qword ptr [rdi +  24], r8    ; uv1 = 0
    mov        eax, dword ptr [rsi +  32]
    mov        dword ptr [rdi +  32], eax   ; colour
    mov        qword ptr [rdi +  36], r8    ; centre = 0
    vmovd      dword ptr [rdi +  44], xmm2  ; uv2 half[2]

    ; Vertex 1
    vextractps dword ptr [rdi +  48], xmm0, 1
    mov        eax, dword ptr [rsi +  48]
    mov        dword ptr [rdi +  52], eax
    vextractps dword ptr [rdi +  56], xmm1, 1
    vmovd      dword ptr [rdi +  60], xmm5
    mov        rax, qword ptr [rsi +  68]
    mov        qword ptr [rdi +  64], rax
    mov        qword ptr [rdi +  72], r8
    mov        eax, dword ptr [rsi +  76]
    mov        dword ptr [rdi +  80], eax
    mov        qword ptr [rdi +  84], r8
    vpextrd    dword ptr [rdi +  92], xmm2, 1

    ; Vertex 2
    vextractps dword ptr [rdi +  96], xmm0, 2
    mov        eax, dword ptr [rsi +  92]
    mov        dword ptr [rdi + 100], eax
    vextractps dword ptr [rdi + 104], xmm1, 2
    vmovd      dword ptr [rdi + 108], xmm6
    mov        rax, qword ptr [rsi + 112]
    mov        qword ptr [rdi + 112], rax
    mov        qword ptr [rdi + 120], r8
    mov        eax, dword ptr [rsi + 120]
    mov        dword ptr [rdi + 128], eax
    mov        qword ptr [rdi + 132], r8
    vpextrd    dword ptr [rdi + 140], xmm2, 2

    ; Vertex 3
    vextractps dword ptr [rdi + 144], xmm0, 3
    mov        eax, dword ptr [rsi + 136]
    mov        dword ptr [rdi + 148], eax
    vextractps dword ptr [rdi + 152], xmm1, 3
    vmovd      dword ptr [rdi + 156], xmm7
    mov        rax, qword ptr [rsi + 156]
    mov        qword ptr [rdi + 160], rax
    mov        qword ptr [rdi + 168], r8
    mov        eax, dword ptr [rsi + 164]
    mov        dword ptr [rdi + 176], eax
    mov        qword ptr [rdi + 180], r8
    vpextrd    dword ptr [rdi + 188], xmm2, 3

    add     rsi, 176                        ; 4 * 44 B
    add     rdi, 192                        ; 4 * 48 B
    sub     edx, 4
    cmp     edx, 4
    jae     pk_loop4

pk_tail:
    test    edx, edx
    jz      pk_done

ALIGN 16
pk_loop1:
    vcvtss2sd xmm0, xmm0, dword ptr [rsi + 0]
    vsubsd  xmm0, xmm0, xmm8
    vcvtsd2ss xmm0, xmm0, xmm0
    vmovss  dword ptr [rdi + 0], xmm0

    mov     eax, dword ptr [rsi + 4]
    mov     dword ptr [rdi + 4], eax

    vcvtss2sd xmm1, xmm1, dword ptr [rsi + 8]
    vsubsd  xmm1, xmm1, xmm9
    vcvtsd2ss xmm1, xmm1, xmm1
    vmovss  dword ptr [rdi + 8], xmm1

    vmovlps xmm4, xmm4, qword ptr [rsi + 12]
    vinsertps xmm4, xmm4, dword ptr [rsi + 20], 28h
    vmulps  xmm4, xmm4, xmm10
    vmaxps  xmm4, xmm4, xmm11
    vminps  xmm4, xmm4, xmm10
    vcvtps2dq xmm4, xmm4
    vpackssdw xmm4, xmm4, xmm4
    vpacksswb xmm4, xmm4, xmm4
    vmovd   dword ptr [rdi + 12], xmm4

    mov     rax, qword ptr [rsi + 24]
    mov     qword ptr [rdi + 16], rax
    mov     qword ptr [rdi + 24], r8
    mov     eax, dword ptr [rsi + 32]
    mov     dword ptr [rdi + 32], eax
    mov     qword ptr [rdi + 36], r8

    vmovq   xmm2, qword ptr [rsi + 36]
    vcvtps2ph xmm2, xmm2, 0
    vmovd   dword ptr [rdi + 44], xmm2

    add     rsi, 44
    add     rdi, 48
    dec     edx
    jnz     pk_loop1

pk_done:
    vzeroupper
    vmovdqa xmm6,  xmmword ptr [rsp +  0]
    vmovdqa xmm7,  xmmword ptr [rsp + 16]
    vmovdqa xmm8,  xmmword ptr [rsp + 32]
    vmovdqa xmm9,  xmmword ptr [rsp + 48]
    vmovdqa xmm10, xmmword ptr [rsp + 64]
    vmovdqa xmm11, xmmword ptr [rsp + 80]
    add     rsp, PK_STK_SIZE
    pop     rdi
    pop     rsi
    ret
shift_pack_spectator_world_verts_avx2 ENDP

END
