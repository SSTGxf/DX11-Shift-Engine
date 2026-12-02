; Hand-written x86-64 AVX2/FMA real-time audio DSP kernels:
;   1. shift_reverb_process_avx2 : 8-comb stereo Schroeder/Freeverb in 1 YMM register
;                                  + power-of-2 bitmask early reflections/predelay
;                                  + 2x2 stereo allpass diffusers.
;   2. shift_mix_loop_f32_avx2   : 8-wide AVX2/FMA f32 PCM voice resampler & mixer
;   3. shift_mix_loop_s16_avx2   : 8-wide AVX2/FMA s16 PCM voice resampler & mixer
;                                  (single vpgatherdd loads packed (s[k], s[k+1]) pairs)
;
; Microsoft x64 ABI: RCX = params ptr.
; Preserves all callee-saved GPRs and XMM6..XMM15; executes vzeroupper before ret.

OPTION CASEMAP:NONE

; ---- ReverbAsmParams offsets ----
REV_IN_STEREO   EQU 0
REV_OUT_STEREO  EQU 8
REV_EARLY_L     EQU 16
REV_EARLY_R     EQU 24
REV_PRE_L       EQU 32
REV_PRE_R       EQU 40
REV_COMB_RING   EQU 48
REV_AP_L0_BUF   EQU 56
REV_AP_L1_BUF   EQU 64
REV_AP_R0_BUF   EQU 72
REV_AP_R1_BUF   EQU 80
REV_FRAMES      EQU 88
REV_ADD_DRY     EQU 92
REV_ER_MASK     EQU 96
REV_ER_IDX      EQU 100
REV_PRE_MASK    EQU 104
REV_PRE_IDX     EQU 108
REV_PRE_DELAY   EQU 112
REV_COMB_MASK   EQU 116
REV_COMB_WIDX   EQU 120
REV_AP_L0_LEN   EQU 124
REV_AP_L0_IDX   EQU 128
REV_AP_L1_LEN   EQU 132
REV_AP_L1_IDX   EQU 136
REV_AP_R0_LEN   EQU 140
REV_AP_R0_IDX   EQU 144
REV_AP_R1_LEN   EQU 148
REV_AP_R1_IDX   EQU 152
REV_AP_FB       EQU 156
REV_SM          EQU 160
REV_TARGET_WET  EQU 164
REV_TARGET_DRY  EQU 168
REV_TARGET_ER   EQU 172
REV_WET_SM      EQU 176
REV_DRY_SM      EQU 180
REV_ER_SM       EQU 184
REV_ER_TAPS_L   EQU 192
REV_ER_TAPS_R   EQU 208
REV_COMB_DELAYS EQU 224
REV_COMB_STORE  EQU 256
REV_COMB_FB     EQU 288
REV_COMB_DAMP   EQU 320
REV_COMB_OMD    EQU 352

; ---- MixLoopParams offsets ----
MIX_PCM         EQU 0
MIX_OUT_BUS     EQU 8
MIX_PCM_LEN     EQU 16
MIX_PHASE       EQU 24
MIX_RATE_RATIO  EQU 32
MIX_FRAMES      EQU 40
MIX_IS_MONO     EQU 44
MIX_GAIN        EQU 48
MIX_T_GAIN      EQU 52
MIX_PITCH       EQU 56
MIX_T_PITCH     EQU 60
MIX_LEFT        EQU 64
MIX_T_LEFT      EQU 68
MIX_RIGHT       EQU 72
MIX_T_RIGHT     EQU 76
MIX_SMOOTH      EQU 80
MIX_SMOOTH8     EQU 84

_RDATA SEGMENT READONLY ALIGN(32)
ALIGN 32
kCombLanes    DWORD 0, 1, 2, 3, 4, 5, 6, 7
kMixLane1to8F REAL4 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0
kMixLane0D    REAL8 0.0, 1.0, 2.0, 3.0
kMixLane4D    REAL8 4.0, 5.0, 6.0, 7.0
kErWeights    REAL4 0.50, -0.35, 0.25, -0.18
kEightD       REAL8 8.0
kHalfF        REAL4 0.5
kNineSixteenthsF REAL4 0.5625
kQuarterF     REAL4 0.25
kOneEighthF   REAL4 0.125
kInv32768F    REAL4 0.000030517578125     ; 1.0f / 32768.0f
kGainEpsF     REAL4 1.0e-5
_RDATA ENDS

.code

; ===========================================================================
; void shift_reverb_process_avx2(ReverbAsmParams* p)
;   RCX = p
; Executes all 8 damped comb filters (4L + 4R) in parallel inside YMM8..YMM14
; with zero integer divisions across early reflections, predelay, and combs.
; ===========================================================================
REV_STK_SIZE EQU 168   ; 10 * 16 B (xmm6..xmm15) + 8 B pad -> 16-byte aligned

ALIGN 16
shift_reverb_process_avx2 PROC FRAME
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
    push    r15
    .pushreg r15
    push    rbp
    .pushreg rbp
    sub     rsp, REV_STK_SIZE
    .allocstack REV_STK_SIZE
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

    mov     r12d, dword ptr [rcx + REV_FRAMES]
    test    r12d, r12d
    jle     rev_done

    mov     rsi, qword ptr [rcx + REV_IN_STEREO]
    mov     rdi, qword ptr [rcx + REV_OUT_STEREO]
    mov     rbx, qword ptr [rcx + REV_COMB_RING]
    mov     r13d, dword ptr [rcx + REV_ER_IDX]
    mov     r14d, dword ptr [rcx + REV_PRE_IDX]
    mov     r15d, dword ptr [rcx + REV_COMB_WIDX]

    ; Pin all 8 comb invariants in YMM8..YMM14
    vmovups ymm8,  ymmword ptr [rcx + REV_COMB_STORE]   ; filter_store[0..7]
    vmovups ymm9,  ymmword ptr [rcx + REV_COMB_FB]      ; feedback[0..7]
    vmovups ymm10, ymmword ptr [rcx + REV_COMB_DAMP]    ; damp[0..7]
    vmovups ymm11, ymmword ptr [rcx + REV_COMB_OMD]     ; (1 - damp)[0..7]
    vmovdqu ymm12, ymmword ptr [rcx + REV_COMB_DELAYS]  ; delay_len[0..7]
    vpbroadcastd ymm13, dword ptr [rcx + REV_COMB_MASK] ; comb_mask[0..7]
    vmovdqa ymm14, ymmword ptr [kCombLanes]             ; [0..7]

    ; Pack [wet_smooth, dry_smooth, early_smooth, 0] in xmm15
    vmovss  xmm15, dword ptr [rcx + REV_WET_SM]
    vinsertps xmm15, xmm15, dword ptr [rcx + REV_DRY_SM], 10h
    vinsertps xmm15, xmm15, dword ptr [rcx + REV_ER_SM], 20h

    ; Pack [target_wet, target_dry, target_early, 0] in xmm7
    vmovss  xmm7, dword ptr [rcx + REV_TARGET_WET]
    vinsertps xmm7, xmm7, dword ptr [rcx + REV_TARGET_DRY], 10h
    vinsertps xmm7, xmm7, dword ptr [rcx + REV_TARGET_ER], 20h

    vbroadcastss xmm6, dword ptr [rcx + REV_SM]

ALIGN 16
rev_sample_loop:
    ; 1. Parameter smoothers: sm_vec += (target - sm_vec) * sm
    vsubps  xmm0, xmm7, xmm15
    vfmadd231ps xmm15, xmm0, xmm6

    ; Load stereo input frame
    vmovss  xmm4, dword ptr [rsi]           ; in_l
    vmovss  xmm5, dword ptr [rsi + 4]       ; in_r
    add     rsi, 8

    ; 2. Early reflections (4 taps L + 4 taps R, power-of-2 bitmask — zero divq!)
    vxorps  xmm2, xmm2, xmm2                ; er_l = 0
    vxorps  xmm3, xmm3, xmm3                ; er_r = 0
    mov     r8, qword ptr [rcx + REV_EARLY_L]
    mov     r9, qword ptr [rcx + REV_EARLY_R]
    mov     ebp, dword ptr [rcx + REV_ER_MASK]
    mov     eax, r13d
    vmovss  dword ptr [r8 + rax*4], xmm4
    vmovss  dword ptr [r9 + rax*4], xmm5

    vpshufd xmm0, xmm15, 0AAh               ; lane 2 = early_smooth
    vucomiss xmm0, dword ptr [kGainEpsF]
    jbe     rev_er_advance

    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_L + 0]
    and     edx, ebp
    vmovss  xmm0, dword ptr [r8 + rdx*4]
    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_L + 4]
    and     edx, ebp
    vinsertps xmm0, xmm0, dword ptr [r8 + rdx*4], 10h
    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_L + 8]
    and     edx, ebp
    vinsertps xmm0, xmm0, dword ptr [r8 + rdx*4], 20h
    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_L + 12]
    and     edx, ebp
    vinsertps xmm0, xmm0, dword ptr [r8 + rdx*4], 30h
    vmulps  xmm0, xmm0, xmmword ptr [kErWeights]
    vhaddps xmm0, xmm0, xmm0
    vhaddps xmm2, xmm0, xmm0                ; xmm2 = er_l

    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_R + 0]
    and     edx, ebp
    vmovss  xmm1, dword ptr [r9 + rdx*4]
    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_R + 4]
    and     edx, ebp
    vinsertps xmm1, xmm1, dword ptr [r9 + rdx*4], 10h
    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_R + 8]
    and     edx, ebp
    vinsertps xmm1, xmm1, dword ptr [r9 + rdx*4], 20h
    mov     edx, r13d
    sub     edx, dword ptr [rcx + REV_ER_TAPS_R + 12]
    and     edx, ebp
    vinsertps xmm1, xmm1, dword ptr [r9 + rdx*4], 30h
    vmulps  xmm1, xmm1, xmmword ptr [kErWeights]
    vhaddps xmm1, xmm1, xmm1
    vhaddps xmm3, xmm1, xmm1                ; xmm3 = er_r

rev_er_advance:
    inc     r13d
    and     r13d, ebp

    ; Pack [in_l, in_r, er_l, er_r] in xmm4 so xmm2/xmm3/xmm5 are free for YMM ops
    vinsertps xmm4, xmm4, xmm5, 10h
    vinsertps xmm4, xmm4, xmm2, 20h
    vinsertps xmm4, xmm4, xmm3, 30h

    ; 3. Predelay (power-of-2 bitmask — zero divq!)
    mov     r8, qword ptr [rcx + REV_PRE_L]
    mov     r9, qword ptr [rcx + REV_PRE_R]
    mov     ebp, dword ptr [rcx + REV_PRE_MASK]
    mov     eax, r14d
    vmovss  dword ptr [r8 + rax*4], xmm4    ; in_l
    vextractps dword ptr [r9 + rax*4], xmm4, 1 ; in_r
    mov     edx, r14d
    sub     edx, dword ptr [rcx + REV_PRE_DELAY]
    and     edx, ebp
    vmovss  xmm0, dword ptr [r8 + rdx*4]
    vaddss  xmm0, xmm0, dword ptr [r9 + rdx*4]
    vmulss  xmm0, xmm0, dword ptr [kHalfF]  ; mono_in = 0.5 * (pre_l + pre_r)
    inc     r14d
    and     r14d, ebp

    ; 4. 8 Parallel Damped Combs in ONE 256-bit YMM register!
    vmovd   xmm1, r15d
    vpbroadcastd ymm1, xmm1                 ; comb_widx[0..7]
    vpsubd  ymm1, ymm1, ymm12               ; comb_widx - comb_delays[k]
    vpand   ymm1, ymm1, ymm13               ; & comb_mask
    vpslld  ymm1, ymm1, 3                   ; * 8
    vpor    ymm1, ymm1, ymm14               ; | k

    vbroadcastss ymm5, xmm0                 ; ymm5 = mono_in[0..7]
    vpcmpeqd ymm3, ymm3, ymm3               ; mask = all-1s (distinct: dst=ymm2, idx=ymm1, mask=ymm3)
    vgatherdps ymm2, dword ptr [rbx + ymm1*4], ymm3 ; ymm2 = comb_out[0..7]

    ; filter_store = comb_out * (1 - damp) + filter_store * damp
    vmulps  ymm0, ymm2, ymm11
    vfmadd231ps ymm0, ymm8, ymm10
    vmovaps ymm8, ymm0

    ; write_val = mono_in + filter_store * feedback
    vfmadd231ps ymm5, ymm8, ymm9
    mov     eax, r15d
    shl     rax, 5                          ; widx * 32 bytes
    vmovups ymmword ptr [rbx + rax], ymm5
    inc     r15d
    and     r15d, dword ptr [rcx + REV_COMB_MASK]

    ; Horizontal sum of L[0..3] and R[4..7], scaled by 0.25
    vextractf128 xmm3, ymm2, 1              ; [R0, R1, R2, R3]
    vhaddps xmm2, xmm2, xmm3                ; [L0+L1, L2+L3, R0+R1, R2+R3]
    vhaddps xmm2, xmm2, xmm2                ; [sumL, sumR, sumL, sumR]
    vbroadcastss xmm0, dword ptr [kQuarterF]
    vmulps  xmm2, xmm2, xmm0                ; xmm2[0] = wl, xmm2[1] = wr
    vpshufd xmm3, xmm2, 55h                 ; xmm3[0] = wr

    ; 5. 2x2 Series Allpass Diffusers (L0 -> L1, R0 -> R1)
    vmovss  xmm5, dword ptr [rcx + REV_AP_FB]
    xor     edx, edx                        ; edx = 0 for branchless cmov wrap

    ; AP L0
    mov     r8, qword ptr [rcx + REV_AP_L0_BUF]
    mov     eax, dword ptr [rcx + REV_AP_L0_IDX]
    vmovss  xmm0, dword ptr [r8 + rax*4]
    vmovss  xmm1, xmm2, xmm2
    vfmadd231ss xmm1, xmm5, xmm0
    vmovss  dword ptr [r8 + rax*4], xmm1
    vfnmadd231ss xmm0, xmm5, xmm1
    vmovss  xmm2, xmm0, xmm0
    inc     eax
    cmp     eax, dword ptr [rcx + REV_AP_L0_LEN]
    cmovae  eax, edx
    mov     dword ptr [rcx + REV_AP_L0_IDX], eax

    ; AP L1
    mov     r8, qword ptr [rcx + REV_AP_L1_BUF]
    mov     eax, dword ptr [rcx + REV_AP_L1_IDX]
    vmovss  xmm0, dword ptr [r8 + rax*4]
    vmovss  xmm1, xmm2, xmm2
    vfmadd231ss xmm1, xmm5, xmm0
    vmovss  dword ptr [r8 + rax*4], xmm1
    vfnmadd231ss xmm0, xmm5, xmm1
    vmovss  xmm2, xmm0, xmm0
    inc     eax
    cmp     eax, dword ptr [rcx + REV_AP_L1_LEN]
    cmovae  eax, edx
    mov     dword ptr [rcx + REV_AP_L1_IDX], eax

    ; AP R0
    mov     r8, qword ptr [rcx + REV_AP_R0_BUF]
    mov     eax, dword ptr [rcx + REV_AP_R0_IDX]
    vmovss  xmm0, dword ptr [r8 + rax*4]
    vmovss  xmm1, xmm3, xmm3
    vfmadd231ss xmm1, xmm5, xmm0
    vmovss  dword ptr [r8 + rax*4], xmm1
    vfnmadd231ss xmm0, xmm5, xmm1
    vmovss  xmm3, xmm0, xmm0
    inc     eax
    cmp     eax, dword ptr [rcx + REV_AP_R0_LEN]
    cmovae  eax, edx
    mov     dword ptr [rcx + REV_AP_R0_IDX], eax

    ; AP R1
    mov     r8, qword ptr [rcx + REV_AP_R1_BUF]
    mov     eax, dword ptr [rcx + REV_AP_R1_IDX]
    vmovss  xmm0, dword ptr [r8 + rax*4]
    vmovss  xmm1, xmm3, xmm3
    vfmadd231ss xmm1, xmm5, xmm0
    vmovss  dword ptr [r8 + rax*4], xmm1
    vfnmadd231ss xmm0, xmm5, xmm1
    vmovss  xmm3, xmm0, xmm0
    inc     eax
    cmp     eax, dword ptr [rcx + REV_AP_R1_LEN]
    cmovae  eax, edx
    mov     dword ptr [rcx + REV_AP_R1_IDX], eax

    ; 6. Final output blend
    vunpcklps xmm2, xmm2, xmm3              ; [wl, wr, ?, ?]
    vpshufd xmm0, xmm15, 00h                ; [wet_s, wet_s, ...]
    vmulps  xmm2, xmm2, xmm0

    vmovhlps xmm1, xmm1, xmm4               ; [er_l, er_r, ...]
    vpshufd xmm0, xmm15, 0AAh               ; [er_s, er_s, ...]
    vfmadd231ps xmm2, xmm1, xmm0

    cmp     dword ptr [rcx + REV_ADD_DRY], 0
    je      rev_store_out
    vpshufd xmm0, xmm15, 55h                ; [dry_s, dry_s, ...]
    vfmadd231ps xmm2, xmm4, xmm0

rev_store_out:
    vmovlps qword ptr [rdi], xmm2
    add     rdi, 8

    dec     r12d
    jnz     rev_sample_loop

    ; Persist updated state
    mov     dword ptr [rcx + REV_ER_IDX], r13d
    mov     dword ptr [rcx + REV_PRE_IDX], r14d
    mov     dword ptr [rcx + REV_COMB_WIDX], r15d
    vmovups ymmword ptr [rcx + REV_COMB_STORE], ymm8
    vmovss  dword ptr [rcx + REV_WET_SM], xmm15
    vextractps dword ptr [rcx + REV_DRY_SM], xmm15, 1
    vextractps dword ptr [rcx + REV_ER_SM], xmm15, 2

rev_done:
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
    add     rsp, REV_STK_SIZE
    pop     rbp
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
shift_reverb_process_avx2 ENDP


; ===========================================================================
; Macro generating both shift_mix_loop_f32_avx2 and shift_mix_loop_s16_avx2
; IS_S16 = 0 -> float32 PCM; IS_S16 = 1 -> int16 PCM (1-gather pair load!)
; ===========================================================================
MIX_STK_SIZE EQU 168

DEFINE_MIX_LOOP MACRO PROC_NAME, IS_S16
ALIGN 16
PROC_NAME PROC FRAME
    push    rbx
    .pushreg rbx
    push    rsi
    .pushreg rsi
    push    rdi
    .pushreg rdi
    push    r12
    .pushreg r12
    sub     rsp, MIX_STK_SIZE
    .allocstack MIX_STK_SIZE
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

    mov     rsi, qword ptr [rcx + MIX_PCM]
    mov     rdi, qword ptr [rcx + MIX_OUT_BUS]
    mov     r8,  qword ptr [rcx + MIX_PCM_LEN]
    mov     r9d, dword ptr [rcx + MIX_FRAMES]
    mov     r12d, dword ptr [rcx + MIX_IS_MONO]
    test    r9d, r9d
    jle     done_&PROC_NAME

    vmovsd  xmm8,  qword ptr [rcx + MIX_PHASE]
    vmovsd  xmm9,  qword ptr [rcx + MIX_RATE_RATIO]
    vcvtsi2sd xmm10, xmm10, r8              ; double(n)
    lea     rax, [r8 - 1]
    vcvtsi2sd xmm11, xmm11, rax             ; double(n - 1)

    vmovss  xmm12, dword ptr [rcx + MIX_GAIN]
    vmovss  xmm13, dword ptr [rcx + MIX_PITCH]
    vmovss  xmm14, dword ptr [rcx + MIX_LEFT]
    vmovss  xmm15, dword ptr [rcx + MIX_RIGHT]

    cmp     r8, 2
    jb      tail_&PROC_NAME
    cmp     r9d, 8
    jl      tail_&PROC_NAME

ALIGN 16
vec8_&PROC_NAME:
    ; Compute chunk pitch & phase step (avg of p_1..p_8 = pitch + 9/16 * dp)
    vmovss  xmm0, dword ptr [rcx + MIX_T_PITCH]
    vsubss  xmm0, xmm0, xmm13
    vmulss  xmm0, xmm0, dword ptr [rcx + MIX_SMOOTH8] ; xmm0 = dp
    vmovss  xmm2, dword ptr [kNineSixteenthsF]
    vfmadd213ss xmm2, xmm0, xmm13                     ; xmm2 = avg_pitch
    vaddss  xmm0, xmm13, xmm0                         ; xmm0 = next_pitch
    vcvtss2sd xmm2, xmm2, xmm2
    vmulsd  xmm2, xmm2, xmm9                ; xmm2 = step (double)

    ; Fast no-wrap check: end_phase = phase + 8 * step < n - 1
    vmulsd  xmm3, xmm2, qword ptr [kEightD]
    vaddsd  xmm3, xmm3, xmm8
    vucomisd xmm3, xmm11
    jae     wrap8_&PROC_NAME

    ; Commit updated pitch
    vmovss  xmm13, xmm0, xmm0

    ; Build 8 exact double phases -> int32 k[0..7] (ymm4) + float frac[0..7] (ymm5)
    vbroadcastsd ymm6, xmm8
    vbroadcastsd ymm7, xmm2
    vmovapd ymm0, ymmword ptr [kMixLane0D]
    vmovapd ymm1, ymmword ptr [kMixLane4D]
    vfmadd213pd ymm0, ymm7, ymm6            ; phase + [0..3]*step
    vfmadd213pd ymm1, ymm7, ymm6            ; phase + [4..7]*step
    vmovsd  xmm8, xmm3, xmm3                ; phase = end_phase

    vcvttpd2dq xmm4, ymm0                   ; k[0..3]
    vcvttpd2dq xmm6, ymm1                   ; k[4..7]
    vcvtdq2pd ymm2, xmm4
    vcvtdq2pd ymm3, xmm6
    vsubpd  ymm0, ymm0, ymm2                ; frac[0..3] (double)
    vsubpd  ymm1, ymm1, ymm3                ; frac[4..7] (double)
    vcvtpd2ps xmm0, ymm0                    ; frac[0..3] (float)
    vcvtpd2ps xmm1, ymm1                    ; frac[4..7] (float)
    vinsertf128 ymm5, ymm0, xmm1, 1         ; ymm5 = frac[0..7]
    vinserti128 ymm4, ymm4, xmm6, 1         ; ymm4 = k[0..7]

    ; Gather and linearly interpolate 8 samples into ymm0
IF IS_S16 EQ 0
    vpcmpeqd ymm2, ymm2, ymm2
    vgatherdps ymm0, dword ptr [rsi + ymm4*4], ymm2     ; a = pcm[k]
    vpcmpeqd ymm3, ymm3, ymm3
    vgatherdps ymm1, dword ptr [rsi + 4 + ymm4*4], ymm3 ; b = pcm[k+1]
    vsubps  ymm1, ymm1, ymm0                            ; b - a
    vfmadd231ps ymm0, ymm1, ymm5                        ; a + (b - a) * frac
ELSE
    ; Single vpgatherdd loads packed int16 pairs (pcm[k], pcm[k+1]) at byte offset k*2!
    vpcmpeqd ymm2, ymm2, ymm2
    vpgatherdd ymm1, dword ptr [rsi + ymm4*2], ymm2
    vpslld  ymm0, ymm1, 16
    vpsrad  ymm0, ymm0, 16                              ; sign-extended a[0..7]
    vpsrad  ymm1, ymm1, 16                              ; sign-extended b[0..7]
    vcvtdq2ps ymm0, ymm0
    vcvtdq2ps ymm1, ymm1
    vsubps  ymm1, ymm1, ymm0
    vfmadd231ps ymm0, ymm1, ymm5
    vbroadcastss ymm2, dword ptr [kInv32768F]
    vmulps  ymm0, ymm0, ymm2                            ; scale by 1/32768
ENDIF

    ; Compute ramped gain[0..7] -> ymm3 and update xmm12 = next_gain
    vmovss  xmm1, dword ptr [rcx + MIX_T_GAIN]
    vsubss  xmm1, xmm1, xmm12
    vmulss  xmm1, xmm1, dword ptr [rcx + MIX_SMOOTH8]   ; delta_gain
    vaddss  xmm2, xmm12, xmm1                           ; next_gain
    vmulss  xmm1, xmm1, dword ptr [kOneEighthF]         ; dg per lane
    vbroadcastss ymm3, xmm12
    vbroadcastss ymm4, xmm1
    vfmadd231ps ymm3, ymm4, ymmword ptr [kMixLane1to8F] ; gain_vec[0..7]
    vmovss  xmm12, xmm2, xmm2                           ; commit next_gain

    ; Zero lanes where gain_vec <= 1e-5
    vbroadcastss ymm4, dword ptr [kGainEpsF]
    vcmpps  ymm4, ymm3, ymm4, 14                        ; _CMP_GT_OS
    vandps  ymm3, ymm3, ymm4
    vmulps  ymm0, ymm0, ymm3                            ; ymm0 = s[0..7]

    test    r12d, r12d
    jnz     mono_store_&PROC_NAME

    ; Stereo ramped left[0..7] (ymm1) and right[0..7] (ymm2)
    vmovss  xmm3, dword ptr [rcx + MIX_T_LEFT]
    vsubss  xmm3, xmm3, xmm14
    vmulss  xmm3, xmm3, dword ptr [rcx + MIX_SMOOTH8]
    vaddss  xmm4, xmm14, xmm3
    vmulss  xmm3, xmm3, dword ptr [kOneEighthF]
    vbroadcastss ymm1, xmm14
    vbroadcastss ymm5, xmm3
    vfmadd231ps ymm1, ymm5, ymmword ptr [kMixLane1to8F] ; left_vec
    vmovss  xmm14, xmm4, xmm4                           ; commit next_left

    vmovss  xmm3, dword ptr [rcx + MIX_T_RIGHT]
    vsubss  xmm3, xmm3, xmm15
    vmulss  xmm3, xmm3, dword ptr [rcx + MIX_SMOOTH8]
    vaddss  xmm4, xmm15, xmm3
    vmulss  xmm3, xmm3, dword ptr [kOneEighthF]
    vbroadcastss ymm2, xmm15
    vbroadcastss ymm5, xmm3
    vfmadd231ps ymm2, ymm5, ymmword ptr [kMixLane1to8F] ; right_vec
    vmovss  xmm15, xmm4, xmm4                           ; commit next_right

    ; Stereo interleave & accumulate 8 stereo frames (16 floats = 64 B)
    vmulps  ymm1, ymm0, ymm1                            ; sl[0..7]
    vmulps  ymm2, ymm0, ymm2                            ; sr[0..7]
    vunpcklps ymm3, ymm1, ymm2                          ; [L0,R0,L1,R1 | L4,R4,L5,R5]
    vunpckhps ymm4, ymm1, ymm2                          ; [L2,R2,L3,R3 | L6,R6,L7,R7]
    vperm2f128 ymm5, ymm3, ymm4, 20h                    ; [L0..R3]
    vperm2f128 ymm6, ymm3, ymm4, 31h                    ; [L4..R7]
    vaddps  ymm5, ymm5, ymmword ptr [rdi]
    vaddps  ymm6, ymm6, ymmword ptr [rdi + 32]
    vmovups ymmword ptr [rdi], ymm5
    vmovups ymmword ptr [rdi + 32], ymm6
    add     rdi, 64
    jmp     next8_&PROC_NAME

mono_store_&PROC_NAME:
    vaddps  ymm0, ymm0, ymmword ptr [rdi]
    vmovups ymmword ptr [rdi], ymm0
    add     rdi, 32

next8_&PROC_NAME:
    sub     r9d, 8
    cmp     r9d, 8
    jge     vec8_&PROC_NAME
    jmp     tail_&PROC_NAME

wrap8_&PROC_NAME:
    mov     ebx, 8
    jmp     scalar_run_&PROC_NAME

tail_&PROC_NAME:
    mov     ebx, r9d

scalar_run_&PROC_NAME:
    test    ebx, ebx
    jle     persist_&PROC_NAME
    sub     r9d, ebx

ALIGN 16
scalar_loop_&PROC_NAME:
    vmovss  xmm6, dword ptr [rcx + MIX_SMOOTH]
    ; gain += (t_gain - gain) * smooth
    vmovss  xmm0, dword ptr [rcx + MIX_T_GAIN]
    vsubss  xmm0, xmm0, xmm12
    vfmadd231ss xmm12, xmm0, xmm6
    ; pitch += (t_pitch - pitch) * smooth
    vmovss  xmm0, dword ptr [rcx + MIX_T_PITCH]
    vsubss  xmm0, xmm0, xmm13
    vfmadd231ss xmm13, xmm0, xmm6
    ; left += (t_left - left) * smooth
    vmovss  xmm0, dword ptr [rcx + MIX_T_LEFT]
    vsubss  xmm0, xmm0, xmm14
    vfmadd231ss xmm14, xmm0, xmm6
    ; right += (t_right - right) * smooth
    vmovss  xmm0, dword ptr [rcx + MIX_T_RIGHT]
    vsubss  xmm0, xmm0, xmm15
    vfmadd231ss xmm15, xmm0, xmm6

    vucomiss xmm12, dword ptr [kGainEpsF]
    jbe     scalar_skip_&PROC_NAME

    ; k = (int64_t)phase, frac = phase - double(k)
    vcvttsd2si rax, xmm8
    vcvtsi2sd xmm1, xmm1, rax
    vsubsd  xmm1, xmm8, xmm1
    vcvtsd2ss xmm1, xmm1, xmm1              ; frac (float)

    ; Wrap k into [0, n-1] without divq
    cmp     rax, r8
    jb      k_ok_&PROC_NAME
    xor     edx, edx
    div     r8
    mov     rax, rdx
k_ok_&PROC_NAME:
    lea     r10, [rax + 1]
    cmp     r10, r8
    jb      k1_ok_&PROC_NAME
    xor     r10d, r10d
k1_ok_&PROC_NAME:

IF IS_S16 EQ 0
    vmovss  xmm0, dword ptr [rsi + rax*4]
    vmovss  xmm2, dword ptr [rsi + r10*4]
    vsubss  xmm2, xmm2, xmm0
    vfmadd231ss xmm0, xmm2, xmm1
ELSE
    movsx   eax, word ptr [rsi + rax*2]
    vcvtsi2ss xmm0, xmm0, eax
    movsx   r10d, word ptr [rsi + r10*2]
    vcvtsi2ss xmm2, xmm2, r10d
    vsubss  xmm2, xmm2, xmm0
    vfmadd231ss xmm0, xmm2, xmm1
    vmulss  xmm0, xmm0, dword ptr [kInv32768F]
ENDIF
    vmulss  xmm0, xmm0, xmm12               ; s = sample * gain

    test    r12d, r12d
    jnz     scalar_mono_&PROC_NAME
    vmulss  xmm2, xmm0, xmm14
    vaddss  xmm2, xmm2, dword ptr [rdi]
    vmovss  dword ptr [rdi], xmm2
    vmulss  xmm3, xmm0, xmm15
    vaddss  xmm3, xmm3, dword ptr [rdi + 4]
    vmovss  dword ptr [rdi + 4], xmm3
    add     rdi, 8
    jmp     scalar_adv_&PROC_NAME

scalar_mono_&PROC_NAME:
    vaddss  xmm0, xmm0, dword ptr [rdi]
    vmovss  dword ptr [rdi], xmm0
    add     rdi, 4
    jmp     scalar_adv_&PROC_NAME

scalar_skip_&PROC_NAME:
    mov     eax, 8
    mov     edx, 4
    test    r12d, r12d
    cmovnz  eax, edx
    add     rdi, rax

scalar_adv_&PROC_NAME:
    ; phase += double(pitch) * rate_ratio; wrap phase < n
    vcvtss2sd xmm0, xmm0, xmm13
    vfmadd231sd xmm8, xmm0, xmm9
wrap_phase_&PROC_NAME:
    vucomisd xmm8, xmm10
    jb      phase_ok_&PROC_NAME
    vsubsd  xmm8, xmm8, xmm10
    jmp     wrap_phase_&PROC_NAME
phase_ok_&PROC_NAME:
    dec     ebx
    jnz     scalar_loop_&PROC_NAME

    ; If more >= 8 frames remain after a boundary-crossing chunk, return to AVX2 path!
    cmp     r8, 2
    jb      tail_&PROC_NAME
    cmp     r9d, 8
    jge     vec8_&PROC_NAME
    jmp     tail_&PROC_NAME

persist_&PROC_NAME:
    vmovsd  qword ptr [rcx + MIX_PHASE], xmm8
    vmovss  dword ptr [rcx + MIX_GAIN], xmm12
    vmovss  dword ptr [rcx + MIX_PITCH], xmm13
    vmovss  dword ptr [rcx + MIX_LEFT], xmm14
    vmovss  dword ptr [rcx + MIX_RIGHT], xmm15

done_&PROC_NAME:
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
    add     rsp, MIX_STK_SIZE
    pop     r12
    pop     rdi
    pop     rsi
    pop     rbx
    ret
PROC_NAME ENDP
ENDM

DEFINE_MIX_LOOP shift_mix_loop_f32_avx2, 0
DEFINE_MIX_LOOP shift_mix_loop_s16_avx2, 1

END
