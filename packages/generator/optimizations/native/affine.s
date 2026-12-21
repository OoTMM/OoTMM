.set noreorder
.set noat
.set mips3
#define CURHI 0x8020
#define CURLO -16892
#define LUT1 0x8009
#define LUT2 0x75e0
.text
.globl rotfast
rotfast:
 move $t9,$ra
 lui $a2,CURHI
 lw $a2,CURLO($a2)
 lw $t1,12($a2)
 lw $t2,28($a2)
 lw $t3,44($a2)
 or $t1,$t1,$t2
 lw $t4,60($a2)
 or $t1,$t1,$t3
 lui $t2,0x3f80
 sll $t1,$t1,1
 xor $t4,$t4,$t2
 or $t1,$t1,$t4
 bnez $t1,fallback
  lui $t5,0x3800
 ori $t5,$t5,256
 lui $t6,LUT1
 addiu $t6,$t6,LUT2
 lh $a3,4($a1)
 beqz $a3,translate
  lwc1 $f4,0($a0)
 bal trig
  srl $t0,$a3,3
 lwc1 $f6,4($a0)
 lwc1 $f8,8($a0)
.macro zr i
 lwc1 $f10,\i($a2)
 lwc1 $f12,16+\i($a2)
 lwc1 $f14,32+\i($a2)
 mul.s $f16,$f10,$f4
 mul.s $f0,$f12,$f6
 mul.s $f14,$f14,$f8
 add.s $f16,$f16,$f0
 lwc1 $f0,48+\i($a2)
 add.s $f16,$f16,$f14
 mul.s $f14,$f10,$f2
 add.s $f16,$f0,$f16
 mul.s $f0,$f12,$f18
 swc1 $f16,48+\i($a2)
 mul.s $f16,$f12,$f2
 add.s $f14,$f14,$f0
 mul.s $f0,$f10,$f18
 swc1 $f14,\i($a2)
 sub.s $f16,$f16,$f0
 swc1 $f16,16+\i($a2)
.endm
 zr 0
 zr 4
 zr 8
 b ystart
  lh $a3,2($a1)
translate:
 lwc1 $f6,4($a0)
 lwc1 $f8,8($a0)
.macro tr i
 lwc1 $f10,\i($a2)
 lwc1 $f12,16+\i($a2)
 lwc1 $f14,32+\i($a2)
 mul.s $f16,$f10,$f4
 mul.s $f0,$f12,$f6
 mul.s $f14,$f14,$f8
 add.s $f16,$f16,$f0
 lwc1 $f0,48+\i($a2)
 add.s $f16,$f16,$f14
 add.s $f16,$f0,$f16
 swc1 $f16,48+\i($a2)
.endm
 tr 0
 tr 4
 tr 8
 lh $a3,2($a1)
ystart:
 beqz $a3,skipY
  lh $t7,0($a1)
 bal trig
  srl $t0,$a3,3
.macro yr i
 lwc1 $f4,\i($a2)
 lwc1 $f6,32+\i($a2)
 mul.s $f8,$f4,$f2
 mul.s $f10,$f6,$f18
 mul.s $f4,$f4,$f18
 mul.s $f6,$f6,$f2
 sub.s $f8,$f8,$f10
 add.s $f4,$f4,$f6
 swc1 $f8,\i($a2)
 swc1 $f4,32+\i($a2)
.endm
 yr 0
 yr 4
 yr 8

skipY:
 beqz $t7,done
  move $a3,$t7
 bal trig
  srl $t0,$a3,3
.macro xr i
 lwc1 $f4,16+\i($a2)
 lwc1 $f6,32+\i($a2)
 mul.s $f8,$f4,$f2
 mul.s $f10,$f6,$f18
 mul.s $f4,$f4,$f18
 mul.s $f6,$f6,$f2
 add.s $f8,$f8,$f10
 sub.s $f4,$f6,$f4
 swc1 $f8,16+\i($a2)
 swc1 $f4,32+\i($a2)
.endm
 xr 0
 xr 4
 xr 8

done:
 jr $t9
  nop
trig:
 andi $t1,$a3,0x4000
 bnezl $t1,1f
  xori $t0,$t0,0x7fe
1:
 andi $t0,$t0,0x7fe
 xori $t1,$t0,0x7fe
 addu $t0,$t0,$t6
 addu $t1,$t1,$t6
 lh $t0,0($t0)
 lh $t1,0($t1)
 sll $t2,$a3,1
 xor $t2,$a3,$t2
 bltzl $a3,2f
  subu $t0,$zero,$t0
2:
 andi $t2,$t2,0x8000
 bnezl $t2,3f
  subu $t1,$zero,$t1
3:
 mtc1 $t5,$f16
 mtc1 $t0,$f18
 mtc1 $t1,$f2
 cvt.s.w $f18,$f18
 cvt.s.w $f2,$f2
 mul.s $f18,$f18,$f16
 jr $ra
  mul.s $f2,$f2,$f16
fallback:
 .word 0x080604bf
  nop
