#ifdef __APPLE__
.section __TEXT,__const
#define NAME(x) _##x
#else
#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
#define NAME(x) x
#endif
.balign 16
.globl NAME(riftToneBegin)
NAME(riftToneBegin):
.incbin "Assets/Tone3000.png"
.globl NAME(riftToneEnd)
NAME(riftToneEnd):
.balign 16
.globl NAME(riftMarkBegin)
NAME(riftMarkBegin):
.incbin "Assets/T3K.png"
.globl NAME(riftMarkEnd)
NAME(riftMarkEnd):
