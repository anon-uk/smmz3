@ Sonic dialog and pause menu portraits. Lives in .sonic_rom so vanilla rodata keeps its size;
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

@ Pause menu status panel portrait (48x48, raw 4bpp), see Sonic_PatchMenuPortrait
.balign 4, 0
.global gSonicMenuPortrait
gSonicMenuPortrait:
	.incbin "graphics/sonic/menu_portrait.4bpp"
.global gSonicMenuPortrait_Pal
gSonicMenuPortrait_Pal:
	.incbin "graphics/sonic/menu_portrait.gbapal"
