; Hand-written x86-64 AVX2/FMA Loop-Blinn vector font rasterizer kernels.
; Microsoft x64 ABI (RCX = params/dst, RDX = src, R8 = count).
; Preserves RBX, RSI, RDI, R12 and XMM6..XMM15; executes vzeroupper before ret.

OPTION CASEMAP:NONE

; VFontTriParams byte offsets (verified via static_assert in vfont.cpp)
OFF_ACC      EQU 0
OFF_STRIDE   EQU 8
OFF_X0       EQU 12
OFF_X1       EQU 16
OFF_Y0       EQU 20
OFF_Y1       EQU 24
OFF_B1_START EQU 28
OFF_DB1_DX   EQU 32
OFF_DB1_DY   EQU 36
OFF_B2_START EQU 40
OFF_DB2_DX   EQU 44
OFF_DB2_DY   EQU 48
OFF_U_START  EQU 52
OFF_DUDX     EQU 56
OFF_DUDY     EQU 60
OFF_V_START  EQU 64
OFF_DVDX     EQU 68
OFF_DVDY     EQU 72
OFF_SIGN     EQU 76
OFF_SDUDX    EQU 80
OFF_SDUDY    EQU 84
OFF_SDVDX    EQU 88
OFF_SDVDY    EQU 92

; Stack frame layout (aligned 16 bytes after prologue):
;   [rsp +   0 .. 159] : saved xmm6..xmm15 (10 * 16 B)
;   [rsp + 160 .. 191] : b1_row (ymm)
;   [rsp + 192 .. 223] : b2_row (ymm)
;   [rsp + 224 .. 255] : u_row  (ymm)
;   [rsp + 256 .. 287] : v_row  (ymm)
;   [rsp + 288 .. 295] : alignment pad (8 B)
STK_SIZE     EQU 296
STK_B1_ROW   EQU 160
STK_B2_ROW   EQU 192
STK_U_ROW    EQU 224
STK_V_ROW    EQU 256

_RDATA SEGMENT READONLY ALIGN(32)
ALIGN 32
kLaneIdxF    REAL4 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0
kLaneIdxI    DWORD 0, 1, 2, 3, 4, 5, 6, 7
kEight       REAL4 8.0
kNegEps      REAL4 -1.0e-5
kOnePlusEps  REAL4 1.00001
kLen2Eps     REAL4 1.0e-12
kHalf        REAL4 0.5
kOne         REAL4 1.0
kOnePoint5   REAL4 1.5
kZero        REAL4 0.0
k255         REAL4 255.0
_RDATA ENDS

.code

; ---------------------------------------------------------------------------
; void shift_vfont_raster_tri_avx2(const VFontTriParams* p)
;   RCX = p
; Rasterizes one Loop-Blinn quadratic curve triangle across [x0..x1] x [y0..y1]
; in 8-pixel AVX2+FMA horizontal chunks with fast zero-mask tile skipping.
; ---------------------------------------------------------------------------
ALIGN 16
shift_vfont_raster_tri_avx2 PROC FRAME
    push    rbx
    .pushreg rbx
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    push    r12
    .pushreg r12
    sub     rsp, STK_SIZE
    .allocstack STK_SIZE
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

    ; Compute row count and width in pixels
    mov     eax, dword ptr [rcx + OFF_Y1]
    mov     edx, dword ptr [rcx + OFF_Y0]
    sub     eax, edx
    jl      done_tri
    inc     eax                             ; eax = num_rows
    mov     r12d, eax

    mov     r8d, dword ptr [rcx + OFF_X1]
    mov     r9d, dword ptr [rcx + OFF_X0]
    sub     r8d, r9d
    jl      done_tri
    inc     r8d                             ; r8d = span_width (pixels per row)

    ; Row pointer = acc + (y0 * stride + x0) * 4
    movsxd  rax, dword ptr [rcx + OFF_STRIDE]
    mov     rbx, rax
    shl     rbx, 2                          ; rbx = stride_bytes
    movsxd  rsi, edx                        ; y0
    imul    rsi, rax                        ; y0 * stride
    movsxd  r10, r9d                        ; x0
    add     rsi, r10
    shl     rsi, 2
    add     rsi, qword ptr [rcx + OFF_ACC]  ; rsi = row_ptr

    ; Build initial 8-pixel row vectors at (x0 + [0..7], y0)
    vmovaps ymm0, ymmword ptr [kLaneIdxF]
    vbroadcastss ymm1, dword ptr [kEight]

    vbroadcastss ymm2, dword ptr [rcx + OFF_DB1_DX]
    vbroadcastss ymm3, dword ptr [rcx + OFF_B1_START]
    vfmadd231ps  ymm3, ymm2, ymm0           ; b1_row = b1_start + [0..7] * db1_dx
    vmovups      ymmword ptr [rsp + STK_B1_ROW], ymm3
    vmulps       ymm12, ymm2, ymm1          ; ymm12 = 8 * db1_dx

    vbroadcastss ymm2, dword ptr [rcx + OFF_DB2_DX]
    vbroadcastss ymm3, dword ptr [rcx + OFF_B2_START]
    vfmadd231ps  ymm3, ymm2, ymm0           ; b2_row = b2_start + [0..7] * db2_dx
    vmovups      ymmword ptr [rsp + STK_B2_ROW], ymm3
    vmulps       ymm13, ymm2, ymm1          ; ymm13 = 8 * db2_dx

    vbroadcastss ymm2, dword ptr [rcx + OFF_DUDX]
    vbroadcastss ymm3, dword ptr [rcx + OFF_U_START]
    vfmadd231ps  ymm3, ymm2, ymm0           ; u_row = u_start + [0..7] * dudx
    vmovups      ymmword ptr [rsp + STK_U_ROW], ymm3
    vmulps       ymm14, ymm2, ymm1          ; ymm14 = 8 * dudx

    vbroadcastss ymm2, dword ptr [rcx + OFF_DVDX]
    vbroadcastss ymm3, dword ptr [rcx + OFF_V_START]
    vfmadd231ps  ymm3, ymm2, ymm0           ; v_row = v_start + [0..7] * dvdx
    vmovups      ymmword ptr [rsp + STK_V_ROW], ymm3
    vmulps       ymm15, ymm2, ymm1          ; ymm15 = 8 * dvdx

ALIGN 16
row_loop:
    vmovups ymm8,  ymmword ptr [rsp + STK_B1_ROW]
    vmovups ymm9,  ymmword ptr [rsp + STK_B2_ROW]
    vmovups ymm10, ymmword ptr [rsp + STK_U_ROW]
    vmovups ymm11, ymmword ptr [rsp + STK_V_ROW]

    mov     rdi, rsi                        ; rdi = cur pixel ptr in row
    mov     edx, r8d                        ; edx = remaining pixels in row

ALIGN 16
x_loop:
    ; Triangle barycentric inclusion test:
    ;   b1 >= -1e-5 && b2 >= -1e-5 && (b1 + b2) <= 1.00001
    vbroadcastss ymm0, dword ptr [kNegEps]
    vcmpps  ymm1, ymm8, ymm0, 13            ; _CMP_GE_OS: b1 >= eps
    vcmpps  ymm2, ymm9, ymm0, 13            ; _CMP_GE_OS: b2 >= eps
    vandps  ymm1, ymm1, ymm2
    vaddps  ymm3, ymm8, ymm9                ; b1 + b2
    vbroadcastss ymm0, dword ptr [kOnePlusEps]
    vcmpps  ymm2, ymm3, ymm0, 2             ; _CMP_LE_OS: b1 + b2 <= 1 - eps
    vandps  ymm1, ymm1, ymm2                ; ymm1 = tri_mask

    ; Apply tail lane mask when remaining pixels < 8
    cmp     edx, 8
    jge     full_8px
    vmovd   xmm0, edx
    vpbroadcastd ymm0, xmm0                 ; ymm0 = rem
    vpcmpgtd ymm0, ymm0, ymmword ptr [kLaneIdxI] ; rem > [0..7]
    vandps  ymm1, ymm1, ymm0                ; ymm1 = active_mask
full_8px:
    vmovmskps eax, ymm1
    test    eax, eax
    jz      next_x

    ; ---- Loop-Blinn quadratic coverage (8 pixels in parallel) ----
    ; g = sign * (u * u - v)
    vmulps  ymm0, ymm10, ymm10              ; u * u
    vsubps  ymm0, ymm0, ymm11               ; u^2 - v
    vbroadcastss ymm2, dword ptr [rcx + OFF_SIGN]
    vmulps  ymm0, ymm0, ymm2                ; ymm0 = g

    ; u2 = 2 * u
    vaddps  ymm2, ymm10, ymm10              ; ymm2 = 2u
    ; gx = 2u * (sign * dudx) - (sign * dvdx)
    vbroadcastss ymm3, dword ptr [rcx + OFF_SDUDX]
    vbroadcastss ymm4, dword ptr [rcx + OFF_SDVDX]
    vfmsub213ps ymm3, ymm2, ymm4            ; ymm3 = gx
    ; gy = 2u * (sign * dudy) - (sign * dvdy)
    vbroadcastss ymm4, dword ptr [rcx + OFF_SDUDY]
    vbroadcastss ymm5, dword ptr [rcx + OFF_SDVDY]
    vfmsub213ps ymm4, ymm2, ymm5            ; ymm4 = gy

    ; len2 = gx*gx + gy*gy
    vmulps  ymm3, ymm3, ymm3
    vfmadd231ps ymm3, ymm4, ymm4            ; ymm3 = len2

    ; Degenerate gradient check: len < 1e-6  <=>  len2 < 1e-12
    vbroadcastss ymm5, dword ptr [kLen2Eps]
    vcmpps  ymm6, ymm3, ymm5, 1             ; _CMP_LT_OS: len2 < 1e-12
    vmaxps  ymm3, ymm3, ymm5                ; safe_len2 = max(len2, 1e-12)

    ; Fast high-precision 1/sqrt(safe_len2) via vrsqrtps + 1 Newton-Raphson FMA step:
    ;   y0 = rsqrt(len2)
    ;   y  = y0 * (1.5 - (0.5 * len2) * (y0 * y0))
    vrsqrtps ymm4, ymm3                     ; y0
    vmulps  ymm5, ymm4, ymm4                ; y0^2
    vbroadcastss ymm2, dword ptr [kHalf]
    vmulps  ymm3, ymm3, ymm2                ; 0.5 * len2
    vbroadcastss ymm7, dword ptr [kOnePoint5]
    vfnmadd231ps ymm7, ymm3, ymm5           ; 1.5 - 0.5*len2*y0^2
    vmulps  ymm4, ymm4, ymm7                ; ymm4 = inv_len (~23-bit IEEE accuracy)

    ; cov_smooth = clamp(0.5 - g * inv_len, 0.0, 1.0)
    ; ymm2 still holds 0.5
    vfnmadd231ps ymm2, ymm0, ymm4           ; 0.5 - g * inv_len
    vxorps  ymm3, ymm3, ymm3                ; 0.0
    vbroadcastss ymm5, dword ptr [kOne]     ; 1.0
    vmaxps  ymm2, ymm2, ymm3
    vminps  ymm2, ymm2, ymm5                ; ymm2 = cov_smooth

    ; cov_degen = (g < 0.0) ? 1.0 : 0.0
    vcmpps  ymm0, ymm0, ymm3, 1             ; _CMP_LT_OS: g < 0
    vandps  ymm0, ymm0, ymm5                ; 1.0 where g < 0 else 0.0

    ; c = (len2 < 1e-12) ? cov_degen : cov_smooth
    vblendvps ymm2, ymm2, ymm0, ymm6        ; ymm2 = c

    ; Source-over blend: a_new = a + c * (1.0 - a)
    vmovups ymm3, ymmword ptr [rdi]         ; a
    vsubps  ymm4, ymm5, ymm3                ; 1.0 - a
    vmovaps ymm7, ymm3                      ; preserve old a
    vfmadd231ps ymm7, ymm2, ymm4            ; a + c * (1.0 - a)
    vblendvps ymm3, ymm3, ymm7, ymm1        ; write only active inside-tri lanes
    vmovups ymmword ptr [rdi], ymm3

next_x:
    add     rdi, 32
    vaddps  ymm8,  ymm8,  ymm12
    vaddps  ymm9,  ymm9,  ymm13
    vaddps  ymm10, ymm10, ymm14
    vaddps  ymm11, ymm11, ymm15
    sub     edx, 8
    jg      x_loop

    ; Advance row-start vectors by dy
    vmovups ymm0, ymmword ptr [rsp + STK_B1_ROW]
    vbroadcastss ymm1, dword ptr [rcx + OFF_DB1_DY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + STK_B1_ROW], ymm0

    vmovups ymm0, ymmword ptr [rsp + STK_B2_ROW]
    vbroadcastss ymm1, dword ptr [rcx + OFF_DB2_DY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + STK_B2_ROW], ymm0

    vmovups ymm0, ymmword ptr [rsp + STK_U_ROW]
    vbroadcastss ymm1, dword ptr [rcx + OFF_DUDY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + STK_U_ROW], ymm0

    vmovups ymm0, ymmword ptr [rsp + STK_V_ROW]
    vbroadcastss ymm1, dword ptr [rcx + OFF_DVDY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + STK_V_ROW], ymm0

    add     rsi, rbx
    dec     r12d
    jnz     row_loop

done_tri:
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
    add     rsp, STK_SIZE
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
shift_vfont_raster_tri_avx2 ENDP

; ---------------------------------------------------------------------------
; void shift_vfont_f32_to_u8_avx2(uint8_t* dst, const float* src, size_t count)
;   RCX = dst, RDX = src, R8 = count
; Converts count floats in [0..1] to uint8_t round(clamp(x, 0, 1) * 255)
; at 32 pixels per iteration using AVX2 packusdw/packuswb.
; ---------------------------------------------------------------------------
ALIGN 16
shift_vfont_f32_to_u8_avx2 PROC FRAME
    .endprolog
    vxorps  ymm4, ymm4, ymm4                ; 0.0f
    vbroadcastss ymm5, dword ptr [k255]     ; 255.0f

    cmp     r8, 32
    jb      tail_8

ALIGN 16
loop_32:
    ; Load 32 floats in 4 ymm registers, scale by 255, clamp to [0, 255]
    vmulps  ymm0, ymm5, ymmword ptr [rdx +  0]
    vmulps  ymm1, ymm5, ymmword ptr [rdx + 32]
    vmulps  ymm2, ymm5, ymmword ptr [rdx + 64]
    vmulps  ymm3, ymm5, ymmword ptr [rdx + 96]

    vmaxps  ymm0, ymm0, ymm4
    vmaxps  ymm1, ymm1, ymm4
    vmaxps  ymm2, ymm2, ymm4
    vmaxps  ymm3, ymm3, ymm4

    vminps  ymm0, ymm0, ymm5
    vminps  ymm1, ymm1, ymm5
    vminps  ymm2, ymm2, ymm5
    vminps  ymm3, ymm3, ymm5

    ; Convert to i32 (round-to-nearest-even)
    vcvtps2dq ymm0, ymm0                    ; [0..3 | 4..7]
    vcvtps2dq ymm1, ymm1                    ; [8..11 | 12..15]
    vcvtps2dq ymm2, ymm2                    ; [16..19 | 20..23]
    vcvtps2dq ymm3, ymm3                    ; [24..27 | 28..31]

    ; Pack i32 -> u16 (in-lane: [0..3, 8..11 | 4..7, 12..15])
    vpackusdw ymm0, ymm0, ymm1
    vpackusdw ymm2, ymm2, ymm3
    ; Fix 64-bit lane order: [0..3, 4..7, 8..11, 12..15]
    vpermq  ymm0, ymm0, 0D8h                ; 11_01_10_00b = (3,1,2,0)
    vpermq  ymm2, ymm2, 0D8h

    ; Pack u16 -> u8 (in-lane: [0..7, 16..23 | 8..15, 24..31])
    vpackuswb ymm0, ymm0, ymm2
    vpermq  ymm0, ymm0, 0D8h                ; [0..7, 8..15, 16..23, 24..31]
    vmovdqu ymmword ptr [rcx], ymm0

    add     rdx, 128
    add     rcx, 32
    sub     r8, 32
    cmp     r8, 32
    jae     loop_32

tail_8:
    cmp     r8, 8
    jb      tail_1

ALIGN 16
loop_8:
    vmulps  ymm0, ymm5, ymmword ptr [rdx]
    vmaxps  ymm0, ymm0, ymm4
    vminps  ymm0, ymm0, ymm5
    vcvtps2dq ymm0, ymm0                    ; [0..3 | 4..7]
    vextracti128 xmm1, ymm0, 1              ; [4..7]
    vpackusdw xmm0, xmm0, xmm1              ; [0..7] u16
    vpackuswb xmm0, xmm0, xmm0              ; [0..7, 0..7] u8
    vmovq   qword ptr [rcx], xmm0

    add     rdx, 32
    add     rcx, 8
    sub     r8, 8
    cmp     r8, 8
    jae     loop_8

tail_1:
    test    r8, r8
    jz      done_cvt
ALIGN 16
loop_1:
    vmovss  xmm0, dword ptr [rdx]
    vmulss  xmm0, xmm0, xmm5
    vmaxss  xmm0, xmm0, xmm4
    vminss  xmm0, xmm0, xmm5
    vcvtss2si eax, xmm0
    mov     byte ptr [rcx], al
    add     rdx, 4
    inc     rcx
    dec     r8
    jnz     loop_1

done_cvt:
    vzeroupper
    ret
shift_vfont_f32_to_u8_avx2 ENDP

END
