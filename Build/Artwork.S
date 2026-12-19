#ifdef __APPLE__
.section __TEXT,__const
.p2align 4
.globl _riftArtBegin
.private_extern _riftArtBegin
_riftArtBegin:
.incbin "Assets/Rift.png"
.globl _riftArtEnd
.private_extern _riftArtEnd
_riftArtEnd:
#else
.section .rodata
.balign 16
.globl riftArtBegin
riftArtBegin:
.incbin "Assets/Rift.png"
.globl riftArtEnd
riftArtEnd:
.section .note.GNU-stack,"",@progbits
#endif
#include "MetalKit.S"
#include "ToneLogo.S"

#include "InterfaceArt.S"
