; Hand-written x86-64 AVX2/FMA livery software triangle rasterizer and
; Porter-Duff RGBA8 compositor kernels for libs/cars/src/livery.cpp.
;
; Microsoft x64 ABI: RCX = params ptr.
; Preserves callee-saved GPRs and XMM6..XMM15; executes vzeroupper before ret.

OPTION CASEMAP:NONE

; ---- LiveryTriParams offsets ----
LT_DST        EQU 0     ; uint8_t* layer_rgba (padded by >= 32 B at end)
LT_STRIDE     EQU 8     ; int32_t stride_bytes (= w * 4)
LT_X0         EQU 12    ; int32_t ix0
LT_X1         EQU 16    ; int32_t ix1 (inclusive)
LT_Y0         EQU 20    ; int32_t iy0
LT_Y1         EQU 24    ; int32_t iy1 (inclusive)
LT_COLOR_RGB  EQU 28    ; uint32_t (cr | (cg << 8) | (cb << 16))
LT_ALPHA255   EQU 32    ; float vert_alpha * 255.0f
LT_D0_START   EQU 36    ; float d0 at (ix0, iy0)
LT_D0_DX      EQU 40
LT_D0_DY      EQU 44
LT_D1_START   EQU 48
LT_D1_DX      EQU 52
LT_D1_DY      EQU 56
LT_D2_START   EQU 60
LT_D2_DX      EQU 64
LT_D2_DY      EQU 68

; Stack layout for shift_livery_raster_tri_avx2 (aligned 16 B after 4 pushes):
;   [rsp +   0 .. 159] : xmm6..xmm15 (160 B)
;   [rsp + 160 .. 191] : d0_row (32 B)
;   [rsp + 192 .. 223] : d1_row (32 B)
;   [rsp + 224 .. 255] : d2_row (32 B)
;   [rsp + 256 .. 263] : pad (8 B) -> total 264 B; 264 + 32 + 8 = 304; 304 % 16 == 0!
LT_STK_SIZE   EQU 264
LT_D0_ROW     EQU 160
LT_D1_ROW     EQU 192
LT_D2_ROW     EQU 224

; ---- LiveryCompRowParams offsets ----
LC_SRC        EQU 0     ; uint8_t* scratch row at clip_x0 (cleared to 0 in place)
LC_DST        EQU 8     ; uint8_t* out_rgba row at clip_x0
LC_MASK       EQU 16    ; const uint8_t* row_mask (NULL => uniform 255)
LC_COUNT      EQU 24    ; int32_t pixel count
LC_IS_MASK    EQU 28    ; int32_t (1 = cutout punch, 0 = source-over blend)
LC_ALPHA_SC   EQU 32    ; float: layer_alpha/255 if mask==NULL, else layer_alpha/(255*255)

LC_STK_SIZE   EQU 168   ; 10 * 16 B (xmm6..xmm15) + 8 B pad -> 16-byte aligned with 4 pushes

_RDATA SEGMENT READONLY ALIGN(32)
ALIGN 32
kLivLaneF     REAL4 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0
kLivLaneI     DWORD 0, 1, 2, 3, 4, 5, 6, 7
kLivEight     REAL4 8.0
kLivNeg06     REAL4 -0.6
kLivHalf      REAL4 0.5
kLivOne       REAL4 1.0
kLivTwo       REAL4 2.0
kLiv255F      REAL4 255.0
kLivInv255F   REAL4 0.00392156862745098   ; 1.0f / 255.0f
kLivOaEps     REAL4 1.0e-5
kLiv255I      DWORD 8 DUP (255)
kLivRgbMask   DWORD 8 DUP (00FFFFFFh)
kLivByteMask  DWORD 8 DUP (000000FFh)
_RDATA ENDS

.code

; ===========================================================================
; void shift_livery_raster_tri_avx2(const LiveryTriParams* p)
;   RCX = p
; Rasterizes one anti-aliased triangle into RGBA8 scratch buffer in 8-pixel
; AVX2/FMA chunks with zero per-pixel divisions and zero scalar tail loop.
; ===========================================================================
ALIGN 16
shift_livery_raster_tri_avx2 PROC FRAME
    push    rbx
    .pushreg rbx
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    push    r12
    .pushreg r12
    sub     rsp, LT_STK_SIZE
    .allocstack LT_STK_SIZE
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

    mov     eax, dword ptr [rcx + LT_Y1]
    mov     edx, dword ptr [rcx + LT_Y0]
    sub     eax, edx
    jl      lt_done
    inc     eax
    mov     r12d, eax                       ; r12d = num_rows

    mov     r8d, dword ptr [rcx + LT_X1]
    mov     r9d, dword ptr [rcx + LT_X0]
    sub     r8d, r9d
    jl      lt_done
    inc     r8d                             ; r8d = span_width

    ; rsi = dst + y0 * stride_bytes + x0 * 4
    movsxd  rbx, dword ptr [rcx + LT_STRIDE]
    movsxd  rsi, edx
    imul    rsi, rbx
    movsxd  rax, r9d
    shl     rax, 2
    add     rsi, rax
    add     rsi, qword ptr [rcx + LT_DST]

    ; Build initial 8-pixel edge distances & 8*dx increments
    vmovaps ymm0, ymmword ptr [kLivLaneF]
    vbroadcastss ymm1, dword ptr [kLivEight]

    vbroadcastss ymm2, dword ptr [rcx + LT_D0_DX]
    vbroadcastss ymm3, dword ptr [rcx + LT_D0_START]
    vfmadd231ps  ymm3, ymm2, ymm0
    vmovups      ymmword ptr [rsp + LT_D0_ROW], ymm3
    vmulps       ymm11, ymm2, ymm1          ; ymm11 = 8 * d0_dx

    vbroadcastss ymm2, dword ptr [rcx + LT_D1_DX]
    vbroadcastss ymm3, dword ptr [rcx + LT_D1_START]
    vfmadd231ps  ymm3, ymm2, ymm0
    vmovups      ymmword ptr [rsp + LT_D1_ROW], ymm3
    vmulps       ymm12, ymm2, ymm1          ; ymm12 = 8 * d1_dx

    vbroadcastss ymm2, dword ptr [rcx + LT_D2_DX]
    vbroadcastss ymm3, dword ptr [rcx + LT_D2_START]
    vfmadd231ps  ymm3, ymm2, ymm0
    vmovups      ymmword ptr [rsp + LT_D2_ROW], ymm3
    vmulps       ymm13, ymm2, ymm1          ; ymm13 = 8 * d2_dx

    ; Pin constants in ymm14, ymm15
    vbroadcastss ymm14, dword ptr [rcx + LT_ALPHA255]
    vpbroadcastd ymm15, dword ptr [rcx + LT_COLOR_RGB]

ALIGN 16
lt_row_loop:
    vmovups ymm8,  ymmword ptr [rsp + LT_D0_ROW]
    vmovups ymm9,  ymmword ptr [rsp + LT_D1_ROW]
    vmovups ymm10, ymmword ptr [rsp + LT_D2_ROW]

    mov     rdi, rsi
    mov     edx, r8d

ALIGN 16
lt_x_loop:
    vminps  ymm0, ymm8, ymm9
    vminps  ymm0, ymm0, ymm10               ; ymm0 = dmin

    vbroadcastss ymm1, dword ptr [kLivNeg06]
    vcmpps  ymm2, ymm0, ymm1, 13            ; dmin >= -0.6f

    cmp     edx, 8
    jge     lt_full8
    vmovd   xmm3, edx
    vpbroadcastd ymm3, xmm3
    vpcmpgtd ymm3, ymm3, ymmword ptr [kLivLaneI] ; rem > [0..7]
    vandps  ymm2, ymm2, ymm3
lt_full8:
    vmovmskps eax, ymm2
    test    eax, eax
    jz      lt_next_x

    ; cov = clamp(dmin + 0.5f, 0.0f, 1.0f)
    vbroadcastss ymm1, dword ptr [kLivHalf]
    vaddps  ymm0, ymm0, ymm1
    vxorps  ymm3, ymm3, ymm3                ; 0.0f
    vbroadcastss ymm4, dword ptr [kLivOne]
    vmaxps  ymm0, ymm0, ymm3
    vminps  ymm0, ymm0, ymm4

    ; add_u8 = clamp(round(cov * alpha255), 0, 255) masked by active lanes
    vmulps  ymm0, ymm0, ymm14
    vcvtps2dq ymm0, ymm0
    vpmaxsd ymm0, ymm0, ymm3                ; >= 0
    vpminsd ymm0, ymm0, ymmword ptr [kLiv255I] ; <= 255
    vpand   ymm0, ymm0, ymm2                ; zero out inactive/tail lanes

    ; Skip memory traffic if all 8 add_u8 == 0
    vptest  ymm0, ymm0
    jz      lt_next_x

    ; Read 8 RGBA8 pixels (32 B)
    vmovdqu ymm4, ymmword ptr [rdi]
    vpsrld  ymm5, ymm4, 24                  ; prev_a = dst[3]
    vpaddd  ymm6, ymm5, ymm0                ; prev + add_u8
    vpminud ymm6, ymm6, ymmword ptr [kLiv255I] ; next_a = min(255, prev + add_u8)

    ; take_rgb = (add_u8 > 0) && (add_u8 >= prev_a)
    vpcmpgtd ymm1, ymm0, ymm3               ; add_u8 > 0
    vpmaxsd  ymm7, ymm0, ymm5               ; max(add_u8, prev_a)
    vpcmpeqd ymm7, ymm7, ymm0               ; add_u8 >= prev_a
    vpand    ymm7, ymm7, ymm1               ; take_rgb mask (dword all-1s / all-0s)

    ; Select RGB: if take_rgb use color_rgb else keep dst RGB
    vpand    ymm4, ymm4, ymmword ptr [kLivRgbMask]
    vpblendvb ymm4, ymm4, ymm15, ymm7       ; blended RGB (alpha byte 0)
    vpslld   ymm6, ymm6, 24                 ; next_a << 24
    vpor     ymm4, ymm4, ymm6
    vmovdqu  ymmword ptr [rdi], ymm4

lt_next_x:
    add     rdi, 32
    vaddps  ymm8,  ymm8,  ymm11
    vaddps  ymm9,  ymm9,  ymm12
    vaddps  ymm10, ymm10, ymm13
    sub     edx, 8
    jg      lt_x_loop

    ; Advance row-start edge distances by dy
    vmovups ymm0, ymmword ptr [rsp + LT_D0_ROW]
    vbroadcastss ymm1, dword ptr [rcx + LT_D0_DY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + LT_D0_ROW], ymm0

    vmovups ymm0, ymmword ptr [rsp + LT_D1_ROW]
    vbroadcastss ymm1, dword ptr [rcx + LT_D1_DY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + LT_D1_ROW], ymm0

    vmovups ymm0, ymmword ptr [rsp + LT_D2_ROW]
    vbroadcastss ymm1, dword ptr [rcx + LT_D2_DY]
    vaddps  ymm0, ymm0, ymm1
    vmovups ymmword ptr [rsp + LT_D2_ROW], ymm0

    add     rsi, rbx
    dec     r12d
    jnz     lt_row_loop

lt_done:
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
    add     rsp, LT_STK_SIZE
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
shift_livery_raster_tri_avx2 ENDP


; ===========================================================================
; void shift_livery_composite_row_avx2(const LiveryCompRowParams* p)
;   RCX = p
; Composites one clipped row of RGBA8 scratch pixels onto out_rgba using
; 8-wide AVX2+FMA Porter-Duff source-over (or cutout mask punch) and zeroes
; scratch in place. Zero 64-bit divisions; zero vdivps (uses vrcpps + NR).
; ===========================================================================
ALIGN 16
shift_livery_composite_row_avx2 PROC FRAME
    push    rbx
    .pushreg rbx
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    push    r12
    .pushreg r12
    sub     rsp, LC_STK_SIZE
    .allocstack LC_STK_SIZE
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

    mov     rsi, qword ptr [rcx + LC_SRC]
    mov     rdi, qword ptr [rcx + LC_DST]
    mov     rbx, qword ptr [rcx + LC_MASK]
    mov     edx, dword ptr [rcx + LC_COUNT]
    mov     r12d, dword ptr [rcx + LC_IS_MASK]
    test    edx, edx
    jle     lc_done

    ; Pin constants
    vbroadcastss ymm11, dword ptr [rcx + LC_ALPHA_SC]
    vbroadcastss ymm12, dword ptr [kLivOne]
    vbroadcastss ymm13, dword ptr [kLivInv255F]
    vbroadcastss ymm14, dword ptr [kLiv255F]
    vmovdqa      ymm15, ymmword ptr [kLivByteMask]
    vpxor        ymm10, ymm10, ymm10        ; zero register for clearing scratch

    cmp     edx, 8
    jl      lc_scalar_tail

ALIGN 16
lc_vec8_loop:
    vmovdqu ymm0, ymmword ptr [rsi]         ; load 8 src RGBA8 pixels
    vmovdqu ymmword ptr [rsi], ymm10        ; clear scratch in place!
    vptest  ymm0, ymm0
    jz      lc_next8

    ; sa = (float(src_a) * alpha_scale) * (mask ? float(mask_a) * (1/255) : 1.0f)
    vpsrld  ymm1, ymm0, 24                  ; sa_u8
    vcvtdq2ps ymm1, ymm1
    vmulps  ymm1, ymm1, ymm11               ; sa_u8 * (alpha / 255)
    test    rbx, rbx
    jz      lc_no_mask8
    vpmovzxbd ymm2, qword ptr [rbx]         ; 8 x uint8 -> 8 x int32
    vcvtdq2ps ymm2, ymm2
    vmulps  ymm2, ymm2, ymm13               ; mask_a / 255
    vmulps  ymm1, ymm1, ymm2                ; ymm1 = sa
lc_no_mask8:
    ; Check if any lane has sa > 0
    vxorps  ymm2, ymm2, ymm2
    vcmpps  ymm8, ymm1, ymm2, 14            ; _CMP_GT_OS: sa > 0
    vmovmskps eax, ymm8
    test    eax, eax
    jz      lc_next8

    vmovdqu ymm2, ymmword ptr [rdi]         ; load 8 dst RGBA8 pixels
    test    r12d, r12d
    jnz     lc_cutout8

    ; ---- Porter-Duff source-over (8 RGBA8 pixels in parallel) ----
    ; ymm0 = src_px, ymm1 = sa, ymm2 = dst_px, ymm8 = (sa > 0)
    vpsrld  ymm3, ymm2, 24                  ; da_u8
    vcvtdq2ps ymm3, ymm3
    vmulps  ymm3, ymm3, ymm13               ; da = da_u8 / 255.0
    vsubps  ymm4, ymm12, ymm1               ; 1.0 - sa
    vmulps  ymm3, ymm3, ymm4                ; ymm3 = da_scaled = da * (1 - sa)
    vaddps  ymm4, ymm1, ymm3                ; ymm4 = oa = sa + da * (1 - sa)

    ; Active mask: (sa > 0) && (oa > 1e-5)
    vbroadcastss ymm5, dword ptr [kLivOaEps]
    vcmpps  ymm6, ymm4, ymm5, 14            ; oa > 1e-5
    vandps  ymm8, ymm8, ymm6
    vmovmskps eax, ymm8
    test    eax, eax
    jz      lc_next8

    ; High-precision 1/oa via vrcpps + 1 Newton-Raphson FMA step:
    ;   y = rcp(max(oa, 1e-5));  inv_oa = y * (2.0 - oa * y)
    vmaxps  ymm5, ymm4, ymm5                ; safe_oa
    vrcpps  ymm6, ymm5
    vbroadcastss ymm7, dword ptr [kLivTwo]
    vfnmadd231ps ymm7, ymm5, ymm6           ; 2.0 - safe_oa * y
    vmulps  ymm5, ymm6, ymm7                ; ymm5 = inv_oa (~23-bit IEEE precision!)

    ; w_src = sa * inv_oa, w_dst = da_scaled * inv_oa
    vmulps  ymm6, ymm1, ymm5                ; ymm6 = w_src
    vmulps  ymm7, ymm3, ymm5                ; ymm7 = w_dst

    ; Channel R (bits 0..7): out_r = clamp(sr*w_src + dr*w_dst, 0, 255)
    vpand   ymm1, ymm0, ymm15               ; sr
    vcvtdq2ps ymm1, ymm1
    vpand   ymm3, ymm2, ymm15               ; dr
    vcvtdq2ps ymm3, ymm3
    vmulps  ymm1, ymm1, ymm6
    vfmadd231ps ymm1, ymm3, ymm7
    vmaxps  ymm1, ymm1, ymm10
    vminps  ymm1, ymm1, ymm14
    vcvttps2dq ymm9, ymm1                   ; ymm9 = packed output (R in bits 0..7)

    ; Channel G (bits 8..15)
    vpsrld  ymm1, ymm0, 8
    vpand   ymm1, ymm1, ymm15
    vcvtdq2ps ymm1, ymm1
    vpsrld  ymm3, ymm2, 8
    vpand   ymm3, ymm3, ymm15
    vcvtdq2ps ymm3, ymm3
    vmulps  ymm1, ymm1, ymm6
    vfmadd231ps ymm1, ymm3, ymm7
    vmaxps  ymm1, ymm1, ymm10
    vminps  ymm1, ymm1, ymm14
    vcvttps2dq ymm1, ymm1
    vpslld  ymm1, ymm1, 8
    vpor    ymm9, ymm9, ymm1

    ; Channel B (bits 16..23)
    vpsrld  ymm1, ymm0, 16
    vpand   ymm1, ymm1, ymm15
    vcvtdq2ps ymm1, ymm1
    vpsrld  ymm3, ymm2, 16
    vpand   ymm3, ymm3, ymm15
    vcvtdq2ps ymm3, ymm3
    vmulps  ymm1, ymm1, ymm6
    vfmadd231ps ymm1, ymm3, ymm7
    vmaxps  ymm1, ymm1, ymm10
    vminps  ymm1, ymm1, ymm14
    vcvttps2dq ymm1, ymm1
    vpslld  ymm1, ymm1, 16
    vpor    ymm9, ymm9, ymm1

    ; Channel A (bits 24..31): clamp(oa * 255.0f, 0, 255)
    vmulps  ymm4, ymm4, ymm14
    vmaxps  ymm4, ymm4, ymm10
    vminps  ymm4, ymm4, ymm14
    vcvttps2dq ymm4, ymm4
    vpslld  ymm4, ymm4, 24
    vpor    ymm9, ymm9, ymm4

    ; Blend onto dst only on active lanes
    vpblendvb ymm2, ymm2, ymm9, ymm8
    vmovdqu ymmword ptr [rdi], ymm2
    jmp     lc_next8

lc_cutout8:
    ; Mask/Cutout punch: dst[3] = clamp(round(dst[3] * (1 - sa)), 0, 255)
    vpsrld  ymm3, ymm2, 24                  ; da_u8
    vcvtdq2ps ymm3, ymm3
    vsubps  ymm4, ymm12, ymm1               ; 1.0 - sa
    vmulps  ymm3, ymm3, ymm4
    vmaxps  ymm3, ymm3, ymm10
    vminps  ymm3, ymm3, ymm14
    vcvtps2dq ymm3, ymm3
    vpslld  ymm3, ymm3, 24
    vpand   ymm4, ymm2, ymmword ptr [kLivRgbMask]
    vpor    ymm4, ymm4, ymm3
    vpblendvb ymm2, ymm2, ymm4, ymm8
    vmovdqu ymmword ptr [rdi], ymm2

lc_next8:
    add     rsi, 32
    add     rdi, 32
    test    rbx, rbx
    jz      lc_next8_nomask
    add     rbx, 8
lc_next8_nomask:
    sub     edx, 8
    cmp     edx, 8
    jge     lc_vec8_loop

lc_scalar_tail:
    test    edx, edx
    jle     lc_done

ALIGN 16
lc_tail_loop:
    mov     eax, dword ptr [rsi]
    mov     dword ptr [rsi], 0              ; clear scratch
    mov     r8d, eax
    shr     r8d, 24                         ; sa_u8
    test    r8d, r8d
    jz      lc_tail_next

    vcvtsi2ss xmm1, xmm1, r8d
    vmulss  xmm1, xmm1, xmm11               ; sa_u8 * alpha_sc
    test    rbx, rbx
    jz      lc_tail_nomask
    movzx   r9d, byte ptr [rbx]
    test    r9d, r9d
    jz      lc_tail_next
    vcvtsi2ss xmm2, xmm2, r9d
    vmulss  xmm2, xmm2, xmm13
    vmulss  xmm1, xmm1, xmm2
lc_tail_nomask:
    test    r12d, r12d
    jnz     lc_tail_cutout

    ; Scalar source-over for 1 pixel
    movzx   r9d, byte ptr [rdi + 3]         ; da_u8
    vcvtsi2ss xmm2, xmm2, r9d
    vmulss  xmm2, xmm2, xmm13               ; da
    vsubss  xmm3, xmm12, xmm1               ; 1 - sa
    vmulss  xmm2, xmm2, xmm3                ; da_scaled
    vaddss  xmm3, xmm1, xmm2                ; oa
    vucomiss xmm3, dword ptr [kLivOaEps]
    jbe     lc_tail_next

    vdivss  xmm4, xmm1, xmm3                ; w_src
    vdivss  xmm5, xmm2, xmm3                ; w_dst

    ; R
    mov     r8d, eax
    and     r8d, 0FFh
    vcvtsi2ss xmm6, xmm6, r8d
    movzx   r9d, byte ptr [rdi + 0]
    vcvtsi2ss xmm7, xmm7, r9d
    vmulss  xmm6, xmm6, xmm4
    vfmadd231ss xmm6, xmm7, xmm5
    vmaxss  xmm6, xmm6, xmm10
    vminss  xmm6, xmm6, xmm14
    vcvttss2si r8d, xmm6
    mov     byte ptr [rdi + 0], r8b

    ; G
    mov     r8d, eax
    shr     r8d, 8
    and     r8d, 0FFh
    vcvtsi2ss xmm6, xmm6, r8d
    movzx   r9d, byte ptr [rdi + 1]
    vcvtsi2ss xmm7, xmm7, r9d
    vmulss  xmm6, xmm6, xmm4
    vfmadd231ss xmm6, xmm7, xmm5
    vmaxss  xmm6, xmm6, xmm10
    vminss  xmm6, xmm6, xmm14
    vcvttss2si r8d, xmm6
    mov     byte ptr [rdi + 1], r8b

    ; B
    mov     r8d, eax
    shr     r8d, 16
    and     r8d, 0FFh
    vcvtsi2ss xmm6, xmm6, r8d
    movzx   r9d, byte ptr [rdi + 2]
    vcvtsi2ss xmm7, xmm7, r9d
    vmulss  xmm6, xmm6, xmm4
    vfmadd231ss xmm6, xmm7, xmm5
    vmaxss  xmm6, xmm6, xmm10
    vminss  xmm6, xmm6, xmm14
    vcvttss2si r8d, xmm6
    mov     byte ptr [rdi + 2], r8b

    ; A
    vmulss  xmm3, xmm3, xmm14
    vmaxss  xmm3, xmm3, xmm10
    vminss  xmm3, xmm3, xmm14
    vcvttss2si r8d, xmm3
    mov     byte ptr [rdi + 3], r8b
    jmp     lc_tail_next

lc_tail_cutout:
    movzx   r9d, byte ptr [rdi + 3]
    vcvtsi2ss xmm2, xmm2, r9d
    vsubss  xmm3, xmm12, xmm1
    vmulss  xmm2, xmm2, xmm3
    vmaxss  xmm2, xmm2, xmm10
    vminss  xmm2, xmm2, xmm14
    vcvtss2si r8d, xmm2
    mov     byte ptr [rdi + 3], r8b

lc_tail_next:
    add     rsi, 4
    add     rdi, 4
    test    rbx, rbx
    jz      lc_tail_nomask_inc
    inc     rbx
lc_tail_nomask_inc:
    dec     edx
    jnz     lc_tail_loop

lc_done:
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
    add     rsp, LC_STK_SIZE
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
shift_livery_composite_row_avx2 ENDP

END
