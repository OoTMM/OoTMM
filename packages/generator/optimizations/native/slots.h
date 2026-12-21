.macro slot_count dst, offset, base
 lbu \dst,\offset(\base)
 addiu $at,\dst,-1
 sltiu $at,$at,50
 beqzl $at,9f
  li \dst,50
9:
.endm
