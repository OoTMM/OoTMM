#include <combo.h>

/* Fast push */
PATCH_START 0x80a33450
  slti at,t8,1
PATCH_END

/* Cache shadows by mirror type and yaw in actor padding. */
PATCH_START 0x80a32a28
  .int 0x10000155 /* b 0x80a32f80 */
   move a0,s2
PATCH_END

PATCH_START 0x80a32ab4
  .int 0x12200141 /* beqz s1,0x80a32fbc */
   lui at,0x3f00
  mtc1 at,$f28
  lui at,0x42b0
  mtc1 at,$f26
  lui at,0x4248
  mtc1 at,$f24
  mov.s $f22,$f28
PATCH_END

/* Loop over borders to fit the cache check. */
PATCH_START 0x80a32f40
  move v0,s2
  addiu v1,s2,64
2:
  sb zero,0(v0)
  sb zero,4032(v0)
  addiu v0,v0,1
  bne v0,v1,2b
   nop
  addiu v0,s2,64
  addiu v1,s2,4032
3:
  sb zero,0(v0)
  sb zero,63(v0)
  addiu v0,v0,64
  bne v0,v1,3b
   nop
  .int 0x10000010 /* b 0x80a32fbc */
   nop

  lhu t0,0xb6(s0)
  lhu t1,0x1c(s0)
  andi t1,t1,3
  addiu t1,t1,1
  sll t1,t1,16
  or t0,t0,t1
  lw s1,0x1190(s0)
  xor s1,s1,t0
  .int 0x1220fea5 /* beqz s1,0x80a32a38 */
   sw t0,0x1190(s0)
  .int 0x1000fea1 /* b 0x80a32a30 */
   li a1,4096
  nop
  nop
  nop
PATCH_END
