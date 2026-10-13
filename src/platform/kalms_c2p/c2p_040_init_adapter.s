; Stack ABI wrapper: upstream six-plane init clobbers the ABI-saved d5.
        section code,code
        xref _c2p1x1_6_c5_040_init
        xdef _native_amiga_c2p_040_init
_native_amiga_c2p_040_init:
        movem.l d3/d5,-(sp)
        move.l 12(sp),d0
        move.l 16(sp),d1
        moveq #0,d3
        move.l 20(sp),d5
        jsr _c2p1x1_6_c5_040_init
        movem.l (sp)+,d3/d5
        rts
