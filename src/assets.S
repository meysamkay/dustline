.section .rodata
.balign 4
.globl menu_begin, menu_end, type_begin, type_end, notices_begin, notices_end
menu_begin:
.incbin "assets/outpost.webp"
menu_end:
.balign 4
type_begin:
.incbin "assets/type.bin"
type_end:
notices_begin:
.incbin "assets/OpenSans-OFL.txt"
.byte 10
.incbin "assets/Liberation-LICENSE.txt"
.byte 10, 0
notices_end:
.section .note.GNU-stack,"",@progbits
