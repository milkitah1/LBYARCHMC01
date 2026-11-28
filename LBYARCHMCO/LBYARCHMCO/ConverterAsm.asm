; imgCvt.asm - x86-64 (Windows x64 ABI) grayscale uint8 -> double converter
;
; void imgCvtGrayIntToDouble(long long n,            ; RCX : number of pixels (width*height)
;                            const unsigned char *in, ; RDX : uint8 input pixels
;                            double *out);            ; R8  : double output pixels
;
; Each output pixel f = i / 255.0  (from the proportion f/i = 1/255)
; Uses scalar SIMD registers (XMM0, XMM1) and scalar SIMD floating-point
; instructions (CVTSI2SD, DIVSD, MOVSD).

default rel
section .data
    k255    dq 255.0

section .text
global imgCvtGrayIntToDouble

imgCvtGrayIntToDouble:
    test    rcx, rcx
    jle     .done                   ; nothing to convert
    movsd   xmm1, [k255]            ; xmm1 = 255.0 (scalar double)

.loop:
    movzx   eax, byte [rdx]         ; eax = zero-extended uint8 pixel
    pxor    xmm0, xmm0              ; clear xmm0 (breaks false dependency on previous result)
    cvtsi2sd xmm0, eax              ; xmm0 = (double) pixel
    divsd   xmm0, xmm1              ; xmm0 = pixel / 255.0
    movsd   [r8], xmm0              ; store double result
    inc     rdx                     ; next input byte
    add     r8, 8                   ; next output double
    dec     rcx
    jnz     .loop

.done:
    ret
