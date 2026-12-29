; (c) 2026 Jeremy Simon Thornton
; fxp16_t fxp_sin(fxp_bam8_t a), fxp16_t fxp_cos(fxp_bam8_t a): BAM8 angle in AL, result in AX (-64..64)
; modifies AX BX CX
;
; one quarter table, 65 entries, 0 to 90 degrees inclusive, and the quadrant symmetries:
;   a = 0..63    sin = T[a]        a = 64..127   sin = T[128 - a] = T[64 - (a & 63)]
;   a = 128..191 sin = -T[a & 63]  a = 192..255  sin = -T[64 - (a & 63)]
; bit 6 of a mirrors the index, bit 7 negates; cos(a) = sin(a + 64). No division, and a byte wraps for free.
; The table lives in the code segment, so it costs no data segment space and needs no DS.

        .8086
        .model  large
        .code

; round(sin(i x 90 / 64 degrees) x 64), i = 0..64
SIN_QUARTER label word
        dw        0,   2,   3,   5,   6,   8,   9,  11      ; 0..7
        dw       12,  14,  16,  17,  19,  20,  22,  23      ; 8..15
        dw       24,  26,  27,  29,  30,  32,  33,  34      ; 16..23
        dw       36,  37,  38,  39,  41,  42,  43,  44      ; 24..31
        dw       45,  46,  47,  48,  49,  50,  51,  52      ; 32..39
        dw       53,  54,  55,  56,  56,  57,  58,  59      ; 40..47
        dw       59,  60,  60,  61,  61,  62,  62,  62      ; 48..55
        dw       63,  63,  63,  64,  64,  64,  64,  64      ; 56..63
        dw       64      ; 64..64

        public fxp_sin
        fxp_sin PROC
            mov     cl, al              ; keep a, for its sign bit
            mov     bl, al
            and     bx, 3Fh             ; BX = a & 63 (and clears BH)
            test    al, 40h             ; 2nd or 4th quadrant?
            jz      LOOK
            neg     bx
            add     bx, 64              ; mirror: 64 - (a & 63), 64..1
LOOK:       shl     bx, 1               ; word index
            mov     ax, cs:SIN_QUARTER[bx]
            test    cl, 80h             ; 3rd or 4th quadrant?
            jz      DONE
            neg     ax
DONE:       ret
        fxp_sin ENDP

        public fxp_cos
        fxp_cos PROC
            add     al, 64              ; cos(a) = sin(a + 90 degrees)
            jmp     fxp_sin             ; same segment: fxp_sin's RETF returns to our caller
        fxp_cos ENDP
        end
