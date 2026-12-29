; (c) 2026 Jeremy Simon Thornton
; fxp16_t fxp_isqrt(fxp16_t x): the square root of a non-negative x in 10:6, the exact floor at this resolution
; x in AX, result in AX; modifies AX BX CX DX (SI and DI saved); fxp_sqrt checks the sign first
;
; widen, then an integer root: W = x << 6, so isqrt(W) is already in 10:6
; the extraction is division free, binary digit by digit: one result bit per pass, 16 passes, only shifts,
; compares and subtracts. From Martin Guy's "Square Root by Abacus Algorithm" (UKC, June 1985), after C.C. Woo's
; "The Fundamental Operations in Bead Arithmetic" (from Kwa Tak Ming's 1922 original).
; looped: 22 bytes against 240 unrolled, about 31% slower (Jeremy's choice, 29 Dec 2026)

        .8086
        .model  large
        .code

        public fxp_isqrt
        fxp_isqrt PROC uses si di
            xor     dx, dx              ; DX:AX = x (non-negative)
            shl     ax, 1               ; DX:AX = W = x << 6
            rcl     dx, 1               ; unrolled: only 6 shifts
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

            xor     bx, bx              ; rem = 0
            xor     si, si              ; root = 0
            mov     cx, 16              ; one pass per result bit

NEXT:       shl     ax, 1               ; bring the next 2 bits of W into rem, one at a time
            rcl     dx, 1
            rcl     bx, 1
            shl     ax, 1
            rcl     dx, 1
            rcl     bx, 1
            shl     si, 1               ; root <<= 1, room for this pass's bit
            mov     di, si
            shl     di, 1
            or      di, 1               ; candidate = (root << 1) | 1
            cmp     bx, di              ; can rem afford it?
            jb      SKIP                ; no: this bit is 0
            sub     bx, di              ; yes: rem -= candidate
            or      si, 1               ; and this bit is 1
SKIP:       loop    NEXT

            mov     ax, si
            ret
        fxp_isqrt ENDP
        end
