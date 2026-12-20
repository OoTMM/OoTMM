.set noreorder
.set noat
.set mips3
.text
 lwc1 $f12,16($sp)
 lwc1 $f14,20($sp)
 mtc1 $a3,$f16
.macro axis k,c
 lwc1 $f0,\k($a0)
 lwc1 $f2,\k($a1)
 lwc1 $f4,\k($a2)
 c.lt.s $f0,$f2
 mov.s $f6,$f0
 bc1t 1f
  mov.s $f8,$f2
 mov.s $f6,$f2
 mov.s $f8,$f0
1:
 c.lt.s $f4,$f6
 nop
 bc1tl 2f
  mov.s $f6,$f4
 c.lt.s $f8,$f4
 nop
 bc1tl 2f
  mov.s $f8,$f4
2:
 sub.s $f6,$f6,$f14
 add.s $f8,$f8,$f14
 c.lt.s \c,$f6
 nop
 bc1t out
  move $v0,$zero
 c.lt.s $f8,\c
 nop
 bc1t out
  nop
.endm
 axis 0,$f12
 axis 8,$f16
 li $v0,1
out:
 jr $ra
  nop
