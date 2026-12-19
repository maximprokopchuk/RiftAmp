.section .rdata,"dr"
.balign 16
.globl riftArtBegin
riftArtBegin:
.incbin "Assets/Rift.png"
.globl riftArtEnd
riftArtEnd:
#include "MetalKit.S"
#include "ToneLogo.S"

#include "InterfaceArt.S"
