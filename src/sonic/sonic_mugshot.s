@ Sonic dialog portrait. Lives in .sonic_rom so vanilla rodata keeps its size;
@ the Zero mugshot entry in src/data/graphic_table/dialog.s points here.
.section .rodata
.balign 4, 0

.global gSonicMugshot
gSonicMugshot:
	.incbin "graphics/sonic/mugshot.4bpp.lz"
.balign 4, 0
.global gSonicMugshot_Pal
gSonicMugshot_Pal:
	.incbin "graphics/sonic/mugshot.gbapal"
