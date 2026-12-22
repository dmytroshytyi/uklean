/* Author : Dmytro Shytyi , date 22:12:2026 */
.section .rodata
.global paquet_debut, paquet_fin
paquet_debut:
.incbin "build/distribution/donnees.zst"
paquet_fin:
.section .note.GNU-stack,"",@progbits
