#ifdef __APPLE__
.section __TEXT,__const
.p2align 4
.globl _riftKitBegin
.private_extern _riftKitBegin
_riftKitBegin:
#else
#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.balign 16
.globl riftKitBegin
riftKitBegin:
#endif
.incbin "Assets/MetalKit.pcm"
#if !defined(__APPLE__) && !defined(_WIN32)
.section .note.GNU-stack,"",@progbits
#endif
