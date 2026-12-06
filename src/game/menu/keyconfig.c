#include "sonic_patch.h"
#include "game.h"
#include "gfx.h"
#include "global.h"
#include "menu.h"
#include "palette_animation.h"

static void KcMenuLoop_Init(struct GameState* g);
static void KcMenuLoop_Update(struct GameState* g);
static void KcMenuLoop_SlideOut(struct GameState* g);
static void KcMenuLoop_Exit(struct GameState* g);

// 01 02 xx xx (BYTE[0x02031978] = 2)
const MenuLoopFunc KeyConfigMenuLoops[4] = {
    KcMenuLoop_Init,
    KcMenuLoop_Update,
    KcMenuLoop_SlideOut,
    KcMenuLoop_Exit,
};

const u8 u8_ARRAY_ARRAY_08386450[3][3] = {
    {5, 6, 6},
    {6, 5, 6},
    {6, 6, 5},
};

const u8 u8_ARRAY_ARRAY_08386459[6][4] = {
    {5, 5, 5, 5}, {5, 6, 6, 6}, {6, 5, 6, 6}, {6, 6, 5, 6}, {6, 6, 6, 5}, {5, 5, 5, 5},
};

// ------------------------------------------------------------------------------------------------------------------------------------

void EachMenuLoop_KeyConfig(struct GameState* g) {
  (KeyConfigMenuLoops[g->mode[2]])(g);
  return;
}

void FUN_080f614c(struct GameState* g, u16* r1);  // vanilla-address trampoline, see sonic_patch.h

// 0x080f5ad4
static void KcMenuLoop_Init(struct GameState* g) {
  struct KeyConfigMenuState* kc = &((g->sceneState).menu).kc;
  kc->y = 0;
  LoadGraphic(&gGraphic_MiscMenu, (void*)CHAR_BASE(1));
  LoadPalette(&gPalette_MiscMenu, 0);
  CpuFastCopy(BGMAP(BG_MISC_MENU), g->menuBgMap1, 960 * 2);
  FUN_080f614c(g, g->menuBgMap1);
  StartPaletteAnimation(67, 0);
  StepPaletteAnimation(67);
  RemovePaletteAnimation(67);
  StartPaletteAnimation(68, 0);
  StartPaletteAnimation(64, 0);
  kc->plttAnimID = 64;
  RequestBgMapTransfer(g->menuBgMap1, (void*)SCREEN_BASE(1), 0x1000);
  g->mode[2] = 2;
}

NAKED static void KcMenuLoop_Update(struct GameState* g) {
  asm(".syntax unified\n\
	push {r4, r5, r6, r7, lr}\n\
	mov r7, sb\n\
	mov r6, r8\n\
	push {r6, r7}\n\
	mov r8, r0\n\
	ldr r0, _080F5C0C @ =0x000064AC\n\
	add r0, r8\n\
	ldr r5, [r0]\n\
	ldr r4, _080F5C10 @ =0x00000DF8\n\
	add r4, r8\n\
	ldrb r0, [r4]\n\
	subs r0, #1\n\
	lsls r0, r0, #0x18\n\
	lsrs r0, r0, #0x18\n\
	cmp r0, #3\n\
	bls _080F5BB6\n\
	mov r0, r8\n\
	bl TrySlideMenu\n\
	lsls r0, r0, #0x18\n\
	cmp r0, #0\n\
	beq _080F5BB6\n\
	b _080F6024\n\
_080F5BB6:\n\
	ldrb r0, [r4]\n\
	mov sb, r0\n\
	movs r7, #0\n\
	ldr r6, _080F5C14 @ =gJoypad\n\
	ldrh r1, [r6, #4]\n\
	movs r0, #0x40\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5BDA\n\
	mov r0, sb\n\
	adds r0, #5\n\
	movs r1, #6\n\
	bl __modsi3\n\
	strb r0, [r4]\n\
	movs r0, #1\n\
	bl PlaySound\n\
_080F5BDA:\n\
	ldrh r1, [r6, #4]\n\
	movs r0, #0x80\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5BF8\n\
	ldrb r0, [r4]\n\
	adds r0, #1\n\
	movs r1, #6\n\
	bl __modsi3\n\
	strb r0, [r4]\n\
	movs r7, #5\n\
	movs r0, #1\n\
	bl PlaySound\n\
_080F5BF8:\n\
	ldrb r0, [r4]\n\
	cmp r0, #5\n\
	bls _080F5C00\n\
	b _080F5F8A\n\
_080F5C00:\n\
	lsls r0, r0, #2\n\
	ldr r1, _080F5C18 @ =_080F5C1C\n\
	adds r0, r0, r1\n\
	ldr r0, [r0]\n\
	mov pc, r0\n\
	.align 2, 0\n\
_080F5C0C: .4byte 0x000064AC\n\
_080F5C10: .4byte 0x00000DF8\n\
_080F5C14: .4byte gJoypad\n\
_080F5C18: .4byte _080F5C1C\n\
_080F5C1C: @ jump table\n\
	.4byte _080F5C34 @ case 0\n\
	.4byte _080F5D04 @ case 1\n\
	.4byte _080F5D74 @ case 2\n\
	.4byte _080F5DF6 @ case 3\n\
	.4byte _080F5E98 @ case 4\n\
	.4byte _080F5F44 @ case 5\n\
_080F5C34:\n\
	ldr r0, _080F5C58 @ =gJoypad\n\
	ldrh r1, [r0, #4]\n\
	movs r0, #0x10\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5C5C\n\
	adds r4, r5, #0\n\
	adds r4, #0xd8\n\
	ldrb r0, [r4]\n\
	adds r0, #1\n\
	movs r1, #3\n\
	bl __modsi3\n\
	strb r0, [r4]\n\
	movs r0, #1\n\
	bl PlaySound\n\
	b _080F5C7A\n\
	.align 2, 0\n\
_080F5C58: .4byte gJoypad\n\
_080F5C5C:\n\
	movs r0, #0x20\n\
	ands r0, r1\n\
	adds r4, r5, #0\n\
	adds r4, #0xd8\n\
	cmp r0, #0\n\
	beq _080F5C7A\n\
	ldrb r0, [r4]\n\
	adds r0, #2\n\
	movs r1, #3\n\
	bl __modsi3\n\
	strb r0, [r4]\n\
	movs r0, #1\n\
	bl PlaySound\n\
_080F5C7A:\n\
	adds r2, r5, #0\n\
	adds r2, #0xb4\n\
	ldrb r4, [r4]\n\
	cmp r4, #0\n\
	bne _080F5CB0\n\
	movs r2, #0x87\n\
	lsls r2, r2, #2\n\
	adds r1, r5, r2\n\
	movs r0, #1\n\
	strh r0, [r1]\n\
	ldr r3, _080F5CAC @ =0x0000021E\n\
	adds r1, r5, r3\n\
	movs r0, #0x80\n\
	lsls r0, r0, #2\n\
	strh r0, [r1]\n\
	adds r0, #0x20\n\
	adds r1, r5, r0\n\
	movs r0, #2\n\
	strh r0, [r1]\n\
	adds r2, #6\n\
	adds r1, r5, r2\n\
	adds r0, #0xfe\n\
	strh r0, [r1]\n\
	b _080F5F8A\n\
	.align 2, 0\n\
_080F5CAC: .4byte 0x0000021E\n\
_080F5CB0:\n\
	cmp r4, #1\n\
	bne _080F5CE0\n\
	movs r3, #0x87\n\
	lsls r3, r3, #2\n\
	adds r0, r5, r3\n\
	strh r4, [r0]\n\
	ldr r0, _080F5CDC @ =0x0000021E\n\
	adds r1, r5, r0\n\
	movs r0, #0x80\n\
	lsls r0, r0, #1\n\
	strh r0, [r1]\n\
	movs r2, #0x88\n\
	lsls r2, r2, #2\n\
	adds r1, r5, r2\n\
	movs r0, #2\n\
	strh r0, [r1]\n\
	adds r3, #6\n\
	adds r1, r5, r3\n\
	movs r0, #0x80\n\
	lsls r0, r0, #2\n\
	strh r0, [r1]\n\
	b _080F5F8A\n\
	.align 2, 0\n\
_080F5CDC: .4byte 0x0000021E\n\
_080F5CE0:\n\
	ldrh r1, [r2, #0x1c]\n\
	movs r3, #0x87\n\
	lsls r3, r3, #2\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
	ldrh r1, [r2, #0x1e]\n\
	adds r3, #2\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
	ldrh r1, [r2, #0x20]\n\
	adds r3, #2\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
	ldrh r1, [r2, #0x22]\n\
	ldr r2, _080F5D00 @ =0x00000222\n\
	b _080F5F2E\n\
	.align 2, 0\n\
_080F5D00: .4byte 0x00000222\n\
_080F5D04:\n\
	adds r0, r5, #0\n\
	adds r0, #0xd8\n\
	ldrb r2, [r0]\n\
	adds r4, r5, #0\n\
	adds r4, #0xb4\n\
	cmp r2, #2\n\
	beq _080F5D14\n\
	b _080F5F38\n\
_080F5D14:\n\
	ldrh r6, [r4, #0x20]\n\
	ldr r0, _080F5D28 @ =gJoypad\n\
	ldrh r1, [r0, #4]\n\
	movs r3, #1\n\
	adds r0, r3, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5D2C\n\
	strh r3, [r4, #0x20]\n\
	b _080F5D42\n\
	.align 2, 0\n\
_080F5D28: .4byte gJoypad\n\
_080F5D2C:\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	bne _080F5D40\n\
	movs r2, #0x80\n\
	lsls r2, r2, #1\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5D4A\n\
_080F5D40:\n\
	strh r2, [r4, #0x20]\n\
_080F5D42:\n\
	movs r0, #2\n\
	bl PlaySound\n\
	b _080F5D5E\n\
_080F5D4A:\n\
	movs r2, #0x80\n\
	lsls r2, r2, #2\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5D5E\n\
	strh r2, [r4, #0x20]\n\
	movs r0, #2\n\
	bl PlaySound\n\
_080F5D5E:\n\
	ldrh r0, [r4, #0x1c]\n\
	ldrh r3, [r4, #0x20]\n\
	cmp r0, r3\n\
	bne _080F5D68\n\
	strh r6, [r4, #0x1c]\n\
_080F5D68:\n\
	ldrh r0, [r4, #0x1e]\n\
	ldrh r1, [r4, #0x20]\n\
	cmp r0, r1\n\
	bne _080F5E66\n\
	strh r6, [r4, #0x1e]\n\
	b _080F5E66\n\
_080F5D74:\n\
	adds r0, r5, #0\n\
	adds r0, #0xd8\n\
	ldrb r2, [r0]\n\
	adds r4, r5, #0\n\
	adds r4, #0xb4\n\
	cmp r2, #2\n\
	beq _080F5D84\n\
	b _080F5F38\n\
_080F5D84:\n\
	ldrh r6, [r4, #0x1c]\n\
	ldr r0, _080F5D98 @ =gJoypad\n\
	ldrh r1, [r0, #4]\n\
	movs r3, #1\n\
	adds r0, r3, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5D9C\n\
	strh r3, [r4, #0x1c]\n\
	b _080F5DB2\n\
	.align 2, 0\n\
_080F5D98: .4byte gJoypad\n\
_080F5D9C:\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	bne _080F5DB0\n\
	movs r2, #0x80\n\
	lsls r2, r2, #1\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5DBA\n\
_080F5DB0:\n\
	strh r2, [r4, #0x1c]\n\
_080F5DB2:\n\
	movs r0, #2\n\
	bl PlaySound\n\
	b _080F5DCE\n\
_080F5DBA:\n\
	movs r2, #0x80\n\
	lsls r2, r2, #2\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5DCE\n\
	strh r2, [r4, #0x1c]\n\
	movs r0, #2\n\
	bl PlaySound\n\
_080F5DCE:\n\
	ldrh r0, [r4, #0x1e]\n\
	ldrh r1, [r4, #0x1c]\n\
	cmp r0, r1\n\
	bne _080F5DD8\n\
	strh r6, [r4, #0x1e]\n\
_080F5DD8:\n\
	ldrh r2, [r4, #0x1c]\n\
	ldrh r0, [r4, #0x20]\n\
	adds r1, r2, #0\n\
	cmp r0, r1\n\
	bne _080F5DE4\n\
	strh r6, [r4, #0x20]\n\
_080F5DE4:\n\
	ldrh r0, [r4, #0x22]\n\
	cmp r0, r1\n\
	bne _080F5DEC\n\
	strh r6, [r4, #0x22]\n\
_080F5DEC:\n\
	movs r3, #0x87\n\
	lsls r3, r3, #2\n\
	adds r0, r5, r3\n\
	strh r2, [r0]\n\
	b _080F5F1A\n\
_080F5DF6:\n\
	adds r0, r5, #0\n\
	adds r0, #0xd8\n\
	ldrb r2, [r0]\n\
	adds r4, r5, #0\n\
	adds r4, #0xb4\n\
	cmp r2, #2\n\
	beq _080F5E06\n\
	b _080F5F38\n\
_080F5E06:\n\
	ldrh r6, [r4, #0x1e]\n\
	ldr r0, _080F5E1C @ =gJoypad\n\
	ldrh r1, [r0, #4]\n\
	movs r3, #1\n\
	adds r0, r3, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5E20\n\
	strh r3, [r4, #0x1e]\n\
	b _080F5E36\n\
	.align 2, 0\n\
_080F5E1C: .4byte gJoypad\n\
_080F5E20:\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	bne _080F5E34\n\
	movs r2, #0x80\n\
	lsls r2, r2, #1\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5E3E\n\
_080F5E34:\n\
	strh r2, [r4, #0x1e]\n\
_080F5E36:\n\
	movs r0, #2\n\
	bl PlaySound\n\
	b _080F5E52\n\
_080F5E3E:\n\
	movs r2, #0x80\n\
	lsls r2, r2, #2\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5E52\n\
	strh r2, [r4, #0x1e]\n\
	movs r0, #2\n\
	bl PlaySound\n\
_080F5E52:\n\
	ldrh r0, [r4, #0x1c]\n\
	ldrh r3, [r4, #0x1e]\n\
	cmp r0, r3\n\
	bne _080F5E5C\n\
	strh r6, [r4, #0x1c]\n\
_080F5E5C:\n\
	ldrh r0, [r4, #0x20]\n\
	ldrh r1, [r4, #0x1e]\n\
	cmp r0, r1\n\
	bne _080F5E66\n\
	strh r6, [r4, #0x20]\n\
_080F5E66:\n\
	ldrh r0, [r4, #0x22]\n\
	cmp r0, r1\n\
	bne _080F5E6E\n\
	strh r6, [r4, #0x22]\n\
_080F5E6E:\n\
	ldrh r1, [r4, #0x1c]\n\
	movs r2, #0x87\n\
	lsls r2, r2, #2\n\
	adds r0, r5, r2\n\
	strh r1, [r0]\n\
	ldrh r1, [r4, #0x1e]\n\
	ldr r3, _080F5E94 @ =0x0000021E\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
	ldrh r1, [r4, #0x20]\n\
	adds r2, #4\n\
	adds r0, r5, r2\n\
	strh r1, [r0]\n\
	ldrh r1, [r4, #0x22]\n\
	adds r3, #4\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
	b _080F5F8A\n\
	.align 2, 0\n\
_080F5E94: .4byte 0x0000021E\n\
_080F5E98:\n\
	adds r0, r5, #0\n\
	adds r0, #0xd8\n\
	ldrb r2, [r0]\n\
	adds r4, r5, #0\n\
	adds r4, #0xb4\n\
	cmp r2, #2\n\
	bne _080F5F38\n\
	ldrh r6, [r4, #0x22]\n\
	ldr r0, _080F5EBC @ =gJoypad\n\
	ldrh r1, [r0, #4]\n\
	movs r3, #1\n\
	adds r0, r3, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5EC0\n\
	strh r3, [r4, #0x22]\n\
	b _080F5ED6\n\
	.align 2, 0\n\
_080F5EBC: .4byte gJoypad\n\
_080F5EC0:\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	bne _080F5ED4\n\
	movs r2, #0x80\n\
	lsls r2, r2, #1\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5EDE\n\
_080F5ED4:\n\
	strh r2, [r4, #0x22]\n\
_080F5ED6:\n\
	movs r0, #2\n\
	bl PlaySound\n\
	b _080F5EF2\n\
_080F5EDE:\n\
	movs r2, #0x80\n\
	lsls r2, r2, #2\n\
	adds r0, r2, #0\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5EF2\n\
	strh r2, [r4, #0x22]\n\
	movs r0, #2\n\
	bl PlaySound\n\
_080F5EF2:\n\
	adds r1, r4, #0\n\
	ldrh r0, [r1, #0x1c]\n\
	ldrh r2, [r1, #0x22]\n\
	cmp r0, r2\n\
	bne _080F5EFE\n\
	strh r6, [r1, #0x1c]\n\
_080F5EFE:\n\
	ldrh r0, [r1, #0x1e]\n\
	ldrh r2, [r1, #0x22]\n\
	cmp r0, r2\n\
	bne _080F5F08\n\
	strh r6, [r1, #0x1e]\n\
_080F5F08:\n\
	ldrh r0, [r1, #0x20]\n\
	cmp r0, r2\n\
	bne _080F5F10\n\
	strh r6, [r1, #0x20]\n\
_080F5F10:\n\
	ldrh r1, [r4, #0x1c]\n\
	movs r3, #0x87\n\
	lsls r3, r3, #2\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
_080F5F1A:\n\
	ldrh r1, [r4, #0x1e]\n\
	ldr r2, _080F5F34 @ =0x0000021E\n\
	adds r0, r5, r2\n\
	strh r1, [r0]\n\
	ldrh r1, [r4, #0x20]\n\
	adds r3, #4\n\
	adds r0, r5, r3\n\
	strh r1, [r0]\n\
	ldrh r1, [r4, #0x22]\n\
	adds r2, #4\n\
_080F5F2E:\n\
	adds r0, r5, r2\n\
	strh r1, [r0]\n\
	b _080F5F8A\n\
	.align 2, 0\n\
_080F5F34: .4byte 0x0000021E\n\
_080F5F38:\n\
	ldr r0, _080F5F40 @ =0x00000DF8\n\
	add r0, r8\n\
	strb r7, [r0]\n\
	b _080F5F8A\n\
	.align 2, 0\n\
_080F5F40: .4byte 0x00000DF8\n\
_080F5F44:\n\
	ldr r0, _080F5F68 @ =gJoypad\n\
	ldrh r1, [r0, #4]\n\
	movs r0, #0x10\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5F6C\n\
	adds r4, r5, #0\n\
	adds r4, #0xd9\n\
	ldrb r0, [r4]\n\
	adds r0, #1\n\
	movs r1, #3\n\
	bl __modsi3\n\
	strb r0, [r4]\n\
	movs r0, #1\n\
	bl PlaySound\n\
	b _080F5F8A\n\
	.align 2, 0\n\
_080F5F68: .4byte gJoypad\n\
_080F5F6C:\n\
	movs r0, #0x20\n\
	ands r0, r1\n\
	cmp r0, #0\n\
	beq _080F5F8A\n\
	adds r4, r5, #0\n\
	adds r4, #0xd9\n\
	ldrb r0, [r4]\n\
	adds r0, #2\n\
	movs r1, #3\n\
	bl __modsi3\n\
	strb r0, [r4]\n\
	movs r0, #1\n\
	bl PlaySound\n\
_080F5F8A:\n\
	ldr r1, _080F5FC8 @ =0x00000ED8\n\
	add r1, r8\n\
	mov r0, r8\n\
	bl FUN_080f614c\n\
	ldr r4, _080F5FCC @ =0x00000DF8\n\
	add r4, r8\n\
	ldrb r0, [r4]\n\
	cmp sb, r0\n\
	beq _080F5FFC\n\
	cmp r0, #5\n\
	bne _080F5FD0\n\
	ldrb r0, [r4, #1]\n\
	bl RemovePaletteAnimation\n\
	movs r0, #0x42\n\
	movs r1, #0\n\
	bl StartPaletteAnimation\n\
	movs r0, #0x42\n\
	bl StepPaletteAnimation\n\
	movs r0, #0x42\n\
	bl RemovePaletteAnimation\n\
	movs r0, #0x41\n\
	movs r1, #0\n\
	bl StartPaletteAnimation\n\
	movs r0, #0x41\n\
	b _080F5FFA\n\
	.align 2, 0\n\
_080F5FC8: .4byte 0x00000ED8\n\
_080F5FCC: .4byte 0x00000DF8\n\
_080F5FD0:\n\
	mov r3, sb\n\
	cmp r3, #5\n\
	bne _080F5FFC\n\
	ldrb r0, [r4, #1]\n\
	bl RemovePaletteAnimation\n\
	movs r0, #0x43\n\
	movs r1, #0\n\
	bl StartPaletteAnimation\n\
	movs r0, #0x43\n\
	bl StepPaletteAnimation\n\
	movs r0, #0x43\n\
	bl RemovePaletteAnimation\n\
	movs r0, #0x40\n\
	movs r1, #0\n\
	bl StartPaletteAnimation\n\
	movs r0, #0x40\n\
_080F5FFA:\n\
	strb r0, [r4, #1]\n\
_080F5FFC:\n\
	movs r0, #0x44\n\
	bl StepPaletteAnimation\n\
	ldr r0, _080F6030 @ =0x00000DF8\n\
	add r0, r8\n\
	ldrb r0, [r0, #1]\n\
	bl StepPaletteAnimation\n\
	ldr r0, _080F6034 @ =0x00000ED8\n\
	add r0, r8\n\
	ldr r1, _080F6038 @ =gVideoRegBuffer+6\n\
	ldrh r2, [r1]\n\
	movs r1, #0xf8\n\
	lsls r1, r1, #5\n\
	ands r1, r2\n\
	lsls r1, r1, #3\n\
	movs r2, #0x80\n\
	lsls r2, r2, #5\n\
	bl RequestBgMapTransfer\n\
_080F6024:\n\
	pop {r3, r4}\n\
	mov r8, r3\n\
	mov sb, r4\n\
	pop {r4, r5, r6, r7}\n\
	pop {r0}\n\
	bx r0\n\
	.align 2, 0\n\
_080F6030: .4byte 0x00000DF8\n\
_080F6034: .4byte 0x00000ED8\n\
_080F6038: .4byte gVideoRegBuffer+6\n\
 .syntax divided\n");
}

static void KcMenuLoop_SlideOut(struct GameState* g) {
  if (MENU->unk_4d == 3) {
    BGOFS(1)->x += 16;
  } else {
    BGOFS(1)->x -= 16;
  }
  BGOFS(1)->x &= 0x1FF;
  if ((BGOFS(1)->x & 0xFF) == 0) {
    MENU->unk_4c = MENU->unk_4d;
    g->mode[2] = 1;
    KcMenuLoop_Exit(g);
  }
}

static void KcMenuLoop_Exit(struct GameState* g) {
  struct KeyConfigMenuState* m;
  RemovePaletteAnimation(68);

  m = &((g->sceneState).menu).kc;
  RemovePaletteAnimation(m->plttAnimID);
}

SONIC_TRAMPOLINE_GLOBAL(FUN_080f60bc, SonicPatch_KcButtonName, 0x90);

// 0x080f614c
// Draws the button labels. The JP routine is laid out for the Japanese menu
// graphics; src/sonic/keyconfig_us.s is the US routine for the English ones.
SONIC_TRAMPOLINE_LOCAL(FUN_080f614c, SonicPatch_KcDrawButtons, 0x448);
