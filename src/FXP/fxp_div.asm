; (c) 2026 Jeremy Simon Thornton
; fxp16_t fxp_div(fxp16_t lhs, fxp16_t rhs): lhs / rhs in 10:6, truncated toward zero, saturated
; lhs in AX, rhs in DX, result in AX; modifies AX BX CX DX
;
; no INT 0 can happen, so no handler is needed (on a 286 or later an INT 0 from IDIV returns to the IDIV
; itself and loops): the divide is of magnitudes with DIV, and only after checking the quotient fits
;   too big          -> FXP_MAX or FXP_MIN by the quotient's sign
;   divide by zero   -> FXP_MAX or FXP_MIN by lhs's sign (0 / 0 gives FXP_MAX): the same check catches it,
;                       as no high word is below a divisor of 0

        .8086
        .model  large
        .code

        public fxp_div
        fxp_div PROC
            mov     bx, dx              ; BX = rhs
            mov     cx, ax
            xor     cx, bx              ; CX sign bit = the quotient's sign (= lhs's sign if rhs is 0)

            xchg    ax, bx              ; |rhs| -> BX
            cwd
            xor     ax, dx
            sub     ax, dx              ; -32768 becomes 8000h, read unsigned as 32768
            xchg    ax, bx
            cwd                         ; |lhs| -> AX
            xor     ax, dx
            sub     ax, dx
            xor     dx, dx              ; DX:AX = |lhs|

            shl     ax, 1               ; DX:AX = |lhs| << 6, the 10:6 rescale
            rcl     dx, 1               ; unrolled: 24 cycles against 118 for a LOOP (as fxp_mul)
            shl     ax, 1
            rcl     dx, 1
            shl     ax, 1
            rcl     dx, 1
            shl     ax, 1
            rcl     dx, 1
            shl     ax, 1
            rcl     dx, 1
            shl     ax, 1
            rcl     dx, 1

            cmp     dx, bx              ; DIV fits 16 bits only if the high word is below the divisor
            jae     SATURATE            ; (and a divisor of 0 always lands here)
            div     bx                  ; AX = |quotient|, DX = remainder (discarded)
            test    cx, cx
            js      NEGATIVE
            test    ax, ax              ; positive: up to 7FFFh
            js      SATURATE
            ret

NEGATIVE:   cmp     ax, 8000h           ; negative: up to 8000h, which negates to itself, -32768
            ja      SATURATE
            neg     ax
            ret

SATURATE:   mov     ax, cx
            cwd                         ; DX = FFFFh if negative
            mov     ax, dx
            xor     ax, 7FFFh           ; 7FFFh if positive, 8000h if negative
            ret
        fxp_div ENDP
        end
