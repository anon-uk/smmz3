#ifndef GUARD_RMZ3_SONIC_H
#define GUARD_RMZ3_SONIC_H

#include "collision.h"
#include "common.h"
#include "entity.h"
#include "gba/gba.h"
#include "types.h"
#include "zero.h"
#include "animation.h"

struct GameState;

// ============================================================================
// Sonic Advance 1 Physics Constants (8.8 fixed point: PIXEL(1) == 0x100 == 256)
// Directly ported from SAT-R/sa2 (GAME_SA1)
// ============================================================================
#define SONIC_ACCEL           0x0008  // Q(8 / 256)
#define SONIC_DECEL           0x0060  // Q(96 / 256)
#define SONIC_FRICTION        0x0008  // Q(8 / 256)
#define SONIC_ROLL_FRICTION   0x0004  // Q(4 / 256)
#define SONIC_ROLL_DECEL      0x0020  // Q(32 / 256)
#define SONIC_SLOPE_FACTOR    0x0020  // Slope gravity factor

#define SONIC_MAX_SPEED       0x0480  // Q(4.5) normal run cap
#define SONIC_RUN_ANIM_SPEED  0x0380  // Q(3.5) switch from walk to full run
#define SONIC_BRAKE_MIN_SPEED 0x0300  // Q(3.0) minimum speed to trigger brake/skid
#define SONIC_TOP_SPEED       0x0900  // Q(9.0) max speed from Spin Dash / slopes
#define SONIC_ROLL_MIN_SPEED  0x0080  // Q(0.5) uncurl threshold

#define SONIC_AIR_ACCEL       0x0010  // Q(16 / 256) = 2 * acceleration
#define SONIC_GRAVITY         0x002A  // Q(42 / 256)
#define SONIC_GRAVITY_UW      0x000C  // Q(12 / 256) underwater
#define SONIC_JUMP_FORCE     -0x04E0  // -Q(4.875)
#define SONIC_JUMP_FORCE_UW  -0x02A0  // -Q(2.625) underwater
#define SONIC_JUMP_CUT       -0x0300  // -Q(3.0) variable jump height cut
#define SONIC_JUMP_CUT_UW    -0x0180  // -Q(1.5) underwater jump cut
#define SONIC_AIR_SPEED_MAX   0x0F00  // Q(15.0)

#define SONIC_HURT_VX         0x0200  // Q(2.0) knockback horizontal
#define SONIC_HURT_VY        -0x0400  // -Q(4.0) knockback vertical
#define SONIC_HURT_GRAVITY    0x0030  // Q(48 / 256)
#define SONIC_INVULN_FRAMES   120     // 2 seconds invulnerability

#define SONIC_HOMING_SPEED    0x0800  // Q(8.0) homing rocket speed
#define SONIC_HOMING_RANGE    PIXEL(128)
#define SONIC_HOMING_MAX_TIME 26
// Mission rank: a ring-losing hit counts as this much damage (vanilla: 6 = 1 point),
// and every SONIC_RANK_RINGS rings held at mission clear refunds one hit
#define SONIC_RANK_HIT_DAMAGE 8
#define SONIC_RANK_RINGS 25
#define SONIC_HOMING_GRACE    20  // contact immunity after homing ends or connects
#define SONIC_BOUNCE_VY      -0x04E0  // Bounce upward after spin/homing/monitor hit

#define SONIC_AIRDASH_TIME     16
#define SONIC_INSTASHIELD_TIME 10
// SA1 character moves (src/game/sa1/stage/player_*.c in SAT-R/sa2)
#define SONIC_FLY_TIME        240     // Tails: ticks every other frame, so 8 seconds
#define SONIC_FLY_LIFT        0x0018  // per frame while rising (up to 30 frames per flap)
#define SONIC_FLY_LIFT_MIN   -0x00C0  // rising stops / a new flap needs vy >= -0.75
#define SONIC_FLY_GRAVITY     0x0008
#define SONIC_GLIDE_START     0x0300  // Knuckles
#define SONIC_GLIDE_SPEED_MAX 0x1200
#define SONIC_GLIDE_FALL      0x0080  // vertical speed eases to 0.5 by 24/256 per frame
#define SONIC_GLIDE_TURN      64      // frames for a full 180 turn
#define SONIC_GLIDE_SLIDE_DECEL 0x0018
#define SONIC_CLIMB_SPEED     0x00C0
#define SONIC_PUNCH_TIME      16
#define SONIC_LEAP_SPEED      0x0400  // Amy
#define SONIC_LEAP_VY        -0x0140
#define SONIC_HAMMER_JUMP_VY -0x0600
#define SONIC_HAMMER_TIME     30
#define SONIC_SOMERSAULT_TIME  18
#define SONIC_SLIDE_TIME       22

// Ring System & OBJ VRAM Allocation (uses Zero's unused weapon tiles 48..55 & OBJ pal 1!)
#define SONIC_START_RINGS         10
#define SONIC_MAX_SCATTER_RINGS   16
#define SONIC_MAX_RINGBOX_POPUPS  4
#define SONIC_RING_LIFETIME       240
#define SONIC_RING_VRAM_TILE      48   // 4 tiles: 48..51
#define SONIC_RINGBOX_VRAM_TILE   52   // 4 tiles: 52..55
#define SONIC_RING_PAL_ID         1    // OBJ Palette 1 (Zero's unused weapon palette!)
#define SONIC_ITEM_VRAM_TILE      56   // 16 tiles: item box icons (ring, shield, invincible, 1-UP)
#define SONIC_AURA_VRAM_TILE      72   // 36 tiles: shield / invincibility aura frame
#define SONIC_ITEM_PAL_ID         5    // OBJ Palette 5 (Zero's unused sub weapon palette)
#define SONIC_INVINC_FRAMES       1200 // 20 seconds

// Tails / Knuckles moves (Q8 subpixels per frame)

// SA1 Sound Effect IDs (matching gSonicSfxHeaders in src/sonic/sonic_sfx.s)
enum SonicSfxId {
  SONIC_SFX_RING = 0,
  SONIC_SFX_SPIN,
  SONIC_SFX_SPINDASH,
  SONIC_SFX_BRAKE,
  SONIC_SFX_JUMP,
  SONIC_SFX_RINGS_LOST,
  SONIC_SFX_HURT,
  SONIC_SFX_TAILS_FLY,
  SONIC_SFX_TAIL_SWIPE,
  SONIC_SFX_SPINDASH_REV,
  SONIC_SFX_GOAL,
  SONIC_SFX_ITEM_BOX,
  SONIC_SFX_SHIELD,
  SONIC_SFX_COUNT,
};

// Sonic animation slots (indices 0..14)
enum SonicAnimId {
  SONIC_ANIM_IDLE = 0,
  SONIC_ANIM_WALK,
  SONIC_ANIM_RUN,
  SONIC_ANIM_SPIN,
  SONIC_ANIM_SPINDASH,
  SONIC_ANIM_BRAKE,
  SONIC_ANIM_CROUCH,
  SONIC_ANIM_FALL,
  SONIC_ANIM_SOMERSAULT,
  SONIC_ANIM_SLIDE,
  SONIC_ANIM_AIRDASH,
  SONIC_ANIM_HURT,
  SONIC_ANIM_DEAD,
  SONIC_ANIM_WALL,
  SONIC_ANIM_DOOR,
  SONIC_ANIM_RING,
  SONIC_ANIM_SPECIAL_A,  // Tails fly, Knuckles glide, Amy air hammer
  SONIC_ANIM_SPECIAL_B,  // Tails tired, Knuckles climb
  SONIC_ANIM_LOOKUP,     // holding Up while standing
  SONIC_ANIM_SPECIAL_C,  // Knuckles glide landing slide, Amy hammer jump
  SONIC_ANIM_SPECIAL_D,  // Knuckles uppercut, Amy dive
  SONIC_ANIM_SPECIAL_E,  // Knuckles holding still on a wall
  SONIC_ANIM_COUNT,
};

// Playable characters (Tails / Knuckles / Amy sprites: src/sonic/char_*.s)
enum SonicCharacter {
  CHAR_SONIC = 0,
  CHAR_TAILS,
  CHAR_KNUCKLES,
  CHAR_AMY,
  CHAR_COUNT,
};

// Movement state machine
enum SonicMoveState {
  SM_IDLE = 0,
  SM_WALK,
  SM_RUN,
  SM_BRAKE,
  SM_CROUCH,
  SM_SPINDASH,
  SM_ROLL,
  SM_SOMERSAULT,
  SM_SLIDE,
  SM_JUMP,
  SM_FALL,
  SM_AIRDASH,
  SM_INSTASHIELD,
  SM_HOMING,
  SM_HURT,
  SM_DEAD,
  SM_WALL_SLIDE,
  SM_STOMP,  // Ice chip: dive straight down
  SM_FLY,    // Tails: flight (actionTimer = flight time left)
  SM_GLIDE,  // Knuckles: glide while A is held
  SM_CLIMB,  // Knuckles: on a wall
  SM_GROUND_SLIDE,  // Knuckles after a glide (A held) / Amy after a dive: slide along the ground
  SM_UPPERCUT,      // Knuckles: third hit of the punch combo
  SM_HAMMER_JUMP,   // Amy: Down+B, a high jump on the hammer
  SM_LEAP,          // Amy: Down+A, her spin dash (comboStep 1 = diving after B)
  SM_SWIRL,         // Amy: Down+B in the air, hammer swirl
};

struct ScatteredRing {
  struct Sprite spr;
  Coords32 coord;
  s32 vx;
  s32 vy;
  u16 timer;
  u8 active;
  u8 pickupDelay;
  u8 resting;  // landed on the floor
};

struct RingBoxPopup {
  struct Sprite spr;
  Coords32 coord;
  u8 timer;
  u8 active;
};

struct SonicState {
  AnimState motion;  // Sonic-only animation state; z->s.motion stays owned by vanilla code
  s32 groundSpeed;
  u8 state;
  u8 animId;
  u8 prevAnimId;
  u8 animTexture;
  u8 spindashRev;
  u8 comboStep;
  u8 actionTimer;
  u8 airActionUsed;
  u8 invulnTimer;
  u8 hitBounceTimer;
  u8 jumpHeld;
  u8 enemyChain;
  u8 facingLeft;
  u8 hudFlashFrame;
  u8 deadTimer;
  u8 initialized;
  u8 ladderDrop;  // Down+Jump: falling through ladder platforms
  u8 airActionDouble;  // Double foot chip: second air action used
  u8 bossDropCount;
  u8 bossDropIDs[4];   // uniqueIDs of bosses that already dropped their reward
  u16 regenTimer;      // Auto-recover head chip
  u8 rankBonusDone;
  u16 ringsLost;   // rings lost to hits this mission (result screen)
  u16 clearRings;  // rings held when the mission was cleared (result screen)
  u8 itemShield;   // shield from an item box: blocks one hit
  u8 character;    // enum SonicCharacter, chosen on the pause menu's Sonic page
  u16 invincTimer; // invincibility from an item box (frames left)
  u8 dropDash;         // Drop Dash charge frames
  u8 orbitShield;      // Orbit Shield: a hit can be blocked this life    // ring bonus applied at mission clear
  struct Collision attackCol[2];  // attack hitbox with the equipped chip's element/power
  u8 homingGrace;  // frames of contact-damage immunity after a homing attack
  u8 onRingBox;    // set by Sonic_UpdateRingBoxes while Sonic stands on a Ring Box
  u8 wroteXFlip;   // X_FLIP value Sonic_UpdateAnim wrote last frame (detects script facing changes)
  u8 menuInfo;  // Sonic page open inside the pause menu (SELECT)
  bool8 comboQueued;  // B pressed again during a punch / hammer swing
  bool8 thunderFlight;  // Tails flying with the Thunder chip: his tails attack
  u32 menuSavedWin[4];  // gWindowRegBuffer while the Sonic page masks menu sprites
  u16 rings;
  u16 nextExtraLifeRings;
  s32 ladderDropY;
  u32 score;
  u32 stageTimerFrames;
  struct Entity* homingTarget;
  struct ScatteredRing scatteredRings[SONIC_MAX_SCATTER_RINGS];
  struct RingBoxPopup ringBoxPopups[SONIC_MAX_RINGBOX_POPUPS];
};

extern struct SonicState gSonic;

// Palette & Sprite assets (src/sonic/sonic_sprites.s)
extern const rgb555 gSonicSpritePalette[16];
extern const rgb555 gSonicRingPalette[16];
extern const struct Graphic gSonicHudGraphic;
extern const struct Palette gSonicHudPalette;

// Sound playback (src/sonic/sonic_rings.c)
void Sonic_PlaySfx(u8 sfxId);

// Core Sonic player functions (src/sonic/sonic_player.c)
void Sonic_Init(struct Zero* z);
void Sonic_Update(struct Zero* z);
void Sonic_OnCollision(struct Zero* z, struct Body* body);
void Sonic_SetAnim(struct Zero* z, u8 animId);
void Sonic_UpdateAnim(struct Zero* z);
bool8 Sonic_IsAttacking(void);
void Sonic_ApplyAttackHitbox(struct Zero* z);

// Rings, Ring Boxes & Score functions (src/sonic/sonic_rings.c)
void Sonic_ResetStageState(void);
void Sonic_ResetStageObjects(void);
void Sonic_AddRings(struct Zero* z, u16 amount);
void Sonic_AddScore(u32 points);
void Sonic_ScatterRings(struct Zero* z);
void Sonic_SpawnDroppedRings(Coords32* coord, u8 count);
void Sonic_UpdateScatteredRings(struct Zero* z);
void Sonic_UpdateRingBoxes(struct Zero* z);
void Sonic_TriggerHurt(struct Zero* z, bool8 hitFromRight);
bool8 Sonic_QuickFeet(struct Zero* z);
const rgb555* Sonic_CharPalette(void);
void Sonic_SetCharacter(struct Zero* z, u8 character);
void Sonic_UpdateAura(struct Zero* z);
void Sonic_TriggerDeath(struct Zero* z);

// Sonic Advance 1 HUD & Pause Menu (src/sonic/sonic_hud.c)
void Sonic_LoadHudGraphics(void);
void Sonic_DrawHud(u16* bg0, struct Zero* z);
bool8 Sonic_PauseMenuUpdate(struct GameState* g);
void Sonic_PatchMenuPortrait(void);

// Chips (src/sonic/sonic_chips.c)
#define SONIC_STOMP_SPEED 0x0800
bool8 Sonic_HasHead(struct Zero* z, u8 chip);
bool8 Sonic_HasBody(struct Zero* z, u8 chip);
bool8 Sonic_HasFoot(struct Zero* z, u8 chip);
u8 Sonic_ChipElement(struct Zero* z);
bool8 Sonic_ConsumeAirAction(struct Zero* z);
bool8 Sonic_CanAirAction(struct Zero* z);
void Sonic_UpdateChips(struct Zero* z);
bool8 Sonic_RingMagnet(struct Zero* z);
bool8 Sonic_SpikeHit(struct Zero* z);
u16 Sonic_StartRings(struct Zero* z);
bool8 Sonic_HasEx(struct Zero* z, u8 id);
bool8 Sonic_OrbitShieldBlock(struct Zero* z);
#define SONIC_DROPDASH_CHARGE 20
#define SONIC_DROPDASH_SPEED 0x0800
extern const u8 gSonicMenuPortrait[];
extern const u8 gSonicMenuPortrait_Pal[];

#endif  // GUARD_RMZ3_SONIC_H
