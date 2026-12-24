.set noreorder
.set noat
.section .dispatch,"ax"
.globl dispatch
dispatch:
#ifdef MM
    lhu $3,12($15)
    blez $17,done
    ori $8,$0,65535
    beq $3,$8,packed
    move $4,$0
    j 0x80134654
    nop
done:
    j 0x80134710
    nop
packed:
    move $4,$15
    move $5,$16
    jal sample
    move $6,$17
    j 0x80134710
    nop
#else
    lhu $11,12($2)
    blez $6,done
    ori $8,$0,65535
    beq $11,$8,packed
    move $12,$0
    j 0x8008a090
    nop
done:
    jr $31
    nop
packed:
    j sample
    move $4,$2
#endif