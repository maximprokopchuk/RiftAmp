#ifdef __APPLE__
.section __TEXT,__const
#define RIFT_SYMBOL(x) _##x
#else
#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
#define RIFT_SYMBOL(x) x
#endif
.balign 16
.globl RIFT_SYMBOL(riftCabsBegin)
RIFT_SYMBOL(riftCabsBegin):
.incbin "Assets/Cabinets.png"
.globl RIFT_SYMBOL(riftCabsEnd)
RIFT_SYMBOL(riftCabsEnd):
.balign 16
.globl RIFT_SYMBOL(riftStompsBegin)
RIFT_SYMBOL(riftStompsBegin):
.incbin "Assets/Stomps.png"
.globl RIFT_SYMBOL(riftStompsEnd)
RIFT_SYMBOL(riftStompsEnd):
#ifndef __APPLE__
.balign 16
.globl RIFT_SYMBOL(riftIconBegin)
RIFT_SYMBOL(riftIconBegin):
.incbin "Assets/Icon/rift-256.png"
.globl RIFT_SYMBOL(riftIconEnd)
RIFT_SYMBOL(riftIconEnd):
#endif
