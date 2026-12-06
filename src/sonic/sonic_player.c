#include "sonic.h"
#include "constants/cyberelf.h"
#include "constants/armor.h"
#include "constants/exskill.h"

#include "animation.h"
#include "collision.h"
#include "constants/metatile.h"
#include "gfx.h"
#include "global.h"
#include "input.h"
#include "motion.h"
#include "overworld.h"
#include "physics.h"
#include "score.h"
#include "sound.h"
#include "vfx.h"
#include "zero.h"

struct SonicState gSonic;

// Sonic sprite tables (src/sonic/sonic_sprites.s)
extern const struct Graphic gSonicGraphicHeader_IDLE[];
extern const struct Graphic gSonicGraphicHeader_WALK[];
extern const struct Graphic gSonicGraphicHeader_RUN[];
extern const struct Graphic gSonicGraphicHeader_SPIN[];
extern const struct Graphic gSonicGraphicHeader_SPINDASH[];
extern const struct Graphic gSonicGraphicHeader_BRAKE[];
extern const struct Graphic gSonicGraphicHeader_CROUCH[];
extern const struct Graphic gSonicGraphicHeader_LOOKUP[];
extern const struct Graphic gSonicGraphicHeader_FALL[];
extern const struct Graphic gSonicGraphicHeader_SOMERSAULT[];
extern const struct Graphic gSonicGraphicHeader_SLIDE[];
extern const struct Graphic gSonicGraphicHeader_AIRDASH[];
extern const struct Graphic gSonicGraphicHeader_HURT[];
extern const struct Graphic gSonicGraphicHeader_DEAD[];
extern const struct Graphic gSonicGraphicHeader_WALL[];
extern const struct Graphic gSonicGraphicHeader_DOOR[];

extern const struct MetaspriteHeader gSonicMetaSprite_IDLE[];
extern const struct MetaspriteHeader gSonicMetaSprite_WALK[];
extern const struct MetaspriteHeader gSonicMetaSprite_RUN[];
extern const struct MetaspriteHeader gSonicMetaSprite_SPIN[];
extern const struct MetaspriteHeader gSonicMetaSprite_SPINDASH[];
extern const struct MetaspriteHeader gSonicMetaSprite_BRAKE[];
extern const struct MetaspriteHeader gSonicMetaSprite_CROUCH[];
extern const struct MetaspriteHeader gSonicMetaSprite_LOOKUP[];
extern const struct MetaspriteHeader gSonicMetaSprite_FALL[];
extern const struct MetaspriteHeader gSonicMetaSprite_SOMERSAULT[];
extern const struct MetaspriteHeader gSonicMetaSprite_SLIDE[];
extern const struct MetaspriteHeader gSonicMetaSprite_AIRDASH[];
extern const struct MetaspriteHeader gSonicMetaSprite_HURT[];
extern const struct MetaspriteHeader gSonicMetaSprite_DEAD[];
extern const struct MetaspriteHeader gSonicMetaSprite_WALL[];
extern const struct MetaspriteHeader gSonicMetaSprite_DOOR[];

extern const AnimCmd* const gSonicAnimSeq_IDLE[];
extern const AnimCmd* const gSonicAnimSeq_WALK[];
extern const AnimCmd* const gSonicAnimSeq_RUN[];
extern const AnimCmd* const gSonicAnimSeq_SPIN[];
extern const AnimCmd* const gSonicAnimSeq_SPINDASH[];
extern const AnimCmd* const gSonicAnimSeq_BRAKE[];
extern const AnimCmd* const gSonicAnimSeq_CROUCH[];
extern const AnimCmd* const gSonicAnimSeq_LOOKUP[];
extern const AnimCmd* const gSonicAnimSeq_FALL[];
extern const AnimCmd* const gSonicAnimSeq_SOMERSAULT[];
extern const AnimCmd* const gSonicAnimSeq_SLIDE[];
extern const AnimCmd* const gSonicAnimSeq_AIRDASH[];
extern const AnimCmd* const gSonicAnimSeq_HURT[];
extern const AnimCmd* const gSonicAnimSeq_DEAD[];
extern const AnimCmd* const gSonicAnimSeq_WALL[];
extern const AnimCmd* const gSonicAnimSeq_DOOR[];

static const struct Graphic* const sSonicGraphics[SONIC_ANIM_COUNT] = {
  gSonicGraphicHeader_IDLE,
  gSonicGraphicHeader_WALK,
  gSonicGraphicHeader_RUN,
  gSonicGraphicHeader_SPIN,
  gSonicGraphicHeader_SPINDASH,
  gSonicGraphicHeader_BRAKE,
  gSonicGraphicHeader_CROUCH,
  gSonicGraphicHeader_FALL,
  gSonicGraphicHeader_SOMERSAULT,
  gSonicGraphicHeader_SLIDE,
  gSonicGraphicHeader_AIRDASH,
  gSonicGraphicHeader_HURT,
  gSonicGraphicHeader_DEAD,
  gSonicGraphicHeader_WALL,
  gSonicGraphicHeader_DOOR,
  NULL,
  gSonicGraphicHeader_AIRDASH,
  gSonicGraphicHeader_SPIN,
  gSonicGraphicHeader_LOOKUP,
  gSonicGraphicHeader_SPIN,
  gSonicGraphicHeader_SPIN,
  gSonicGraphicHeader_SPIN,
};

static const struct MetaspriteHeader* const sSonicMetasprites[SONIC_ANIM_COUNT] = {
  gSonicMetaSprite_IDLE,
  gSonicMetaSprite_WALK,
  gSonicMetaSprite_RUN,
  gSonicMetaSprite_SPIN,
  gSonicMetaSprite_SPINDASH,
  gSonicMetaSprite_BRAKE,
  gSonicMetaSprite_CROUCH,
  gSonicMetaSprite_FALL,
  gSonicMetaSprite_SOMERSAULT,
  gSonicMetaSprite_SLIDE,
  gSonicMetaSprite_AIRDASH,
  gSonicMetaSprite_HURT,
  gSonicMetaSprite_DEAD,
  gSonicMetaSprite_WALL,
  gSonicMetaSprite_DOOR,
  NULL,
  gSonicMetaSprite_AIRDASH,
  gSonicMetaSprite_SPIN,
  gSonicMetaSprite_LOOKUP,
  gSonicMetaSprite_SPIN,
  gSonicMetaSprite_SPIN,
  gSonicMetaSprite_SPIN,
};

static const AnimCmd* const* const sSonicAnimSeqs[SONIC_ANIM_COUNT] = {
  gSonicAnimSeq_IDLE,
  gSonicAnimSeq_WALK,
  gSonicAnimSeq_RUN,
  gSonicAnimSeq_SPIN,
  gSonicAnimSeq_SPINDASH,
  gSonicAnimSeq_BRAKE,
  gSonicAnimSeq_CROUCH,
  gSonicAnimSeq_FALL,
  gSonicAnimSeq_SOMERSAULT,
  gSonicAnimSeq_SLIDE,
  gSonicAnimSeq_AIRDASH,
  gSonicAnimSeq_HURT,
  gSonicAnimSeq_DEAD,
  gSonicAnimSeq_WALL,
  gSonicAnimSeq_DOOR,
  NULL,
  gSonicAnimSeq_AIRDASH,
  gSonicAnimSeq_SPIN,
  gSonicAnimSeq_LOOKUP,
  gSonicAnimSeq_SPIN,
  gSonicAnimSeq_SPIN,
  gSonicAnimSeq_SPIN,
};

extern const rgb555 gTailsSpritePalette[16], gKnucklesSpritePalette[16], gAmySpritePalette[16];
extern const struct Graphic* const gTailsGraphics[], *const gKnucklesGraphics[], *const gAmyGraphics[];
extern const struct MetaspriteHeader* const gTailsMetaSprites[], *const gKnucklesMetaSprites[], *const gAmyMetaSprites[];
extern const AnimCmd* const* const gTailsAnimSeqs[], *const* const gKnucklesAnimSeqs[], *const* const gAmyAnimSeqs[];

static const struct Graphic* const* const sCharGraphics[CHAR_COUNT] = {sSonicGraphics, gTailsGraphics, gKnucklesGraphics, gAmyGraphics};
static const struct MetaspriteHeader* const* const sCharMetasprites[CHAR_COUNT] = {sSonicMetasprites, gTailsMetaSprites, gKnucklesMetaSprites, gAmyMetaSprites};
static const AnimCmd* const* const* const sCharAnimSeqs[CHAR_COUNT] = {sSonicAnimSeqs, gTailsAnimSeqs, gKnucklesAnimSeqs, gAmyAnimSeqs};
static const rgb555* const sCharPalettes[CHAR_COUNT] = {gSonicSpritePalette, gTailsSpritePalette, gKnucklesSpritePalette, gAmySpritePalette};

#define CHAR_ID() ((gSonic.character < CHAR_COUNT) ? gSonic.character : CHAR_SONIC)
#define ANIM_SEQS (sCharAnimSeqs[CHAR_ID()])
#define ANIM_METAS (sCharMetasprites[CHAR_ID()])
#define ANIM_GFX (sCharGraphics[CHAR_ID()])

const rgb555* Sonic_CharPalette(void) {
  return sCharPalettes[CHAR_ID()];
}

void Sonic_SetCharacter(struct Zero* z, u8 character) {
  gSonic.character = (character < CHAR_COUNT) ? character : CHAR_SONIC;
  CpuFastCopy(Sonic_CharPalette(), &gPaletteManager.buf[256 + 0], 32);
  CpuFastCopy(Sonic_CharPalette(), &gPaletteManager.buf[256 + 192], 32);
  gSonic.motion.table = NULL;  // restart the animation from the new set
  (void)z;
}

// Exact SA1 Spin Dash launch speeds (from SAT-R/sa2 sSpinDashSpeeds[9])
static const s16 sSpinDashSpeeds[9] = {
  0x0600, 0x0660, 0x06C0, 0x0720, 0x0780, 0x07E0, 0x0840, 0x08A0, 0x0900,
};

// Sonic chain score table (100 -> 200 -> 500 -> 1000)
static const u16 sEnemyChainPoints[4] = { 100, 200, 500, 1000 };

// Terrain bounding boxes aligned with MMZ3's gZeroRanges[POSTURE_IDLE]
static const struct Rect sSonicStandRange = { 0, -PIXEL(15), PIXEL(16), PIXEL(30) };
static const struct Rect sSonicCurlRange  = { 0, -PIXEL(11), PIXEL(16), PIXEL(22) };

// Native MMZ3 attack collision templates (paired with vanilla-compatible DRP!)
static const struct Collision sSonicSpinCollision[2] = {
  {
    kind : DDP,
    faction : FACTION_ALLY,
    special : 0,
    damage : 6,
    atkType : ATK_SABER,
    element : 0,
    nature : 0,
    comboLv : 0,
    hitzone : 0,
    hardness : 0,
    unk_0a : 0,
    remaining : 1,
    layer : 0xFFFFFFFF,
    range : { 0, -PIXEL(14), PIXEL(26), PIXEL(26) },
  },
  {
    kind : DRP,
    faction : FACTION_ALLY,
    special : HALFABLE,
    damage : 0,
    LAYER(0xFFFFFFFF),
    hitzone : 1,
    hardness : HARDNESS_B3,
    unk_0a : 0x04,
    remaining : 0,
    range : { -PIXEL(1), -PIXEL(12), PIXEL(12), PIXEL(18) },
  },
};

// Homing attack reaches further than the enemy's contact hitbox, so the hit lands first
static const struct Collision sSonicHomingCollision[1] = {
  {
    kind : DDP,
    faction : FACTION_ALLY,
    special : 0,
    damage : 6,
    atkType : ATK_SABER,
    element : 0,
    nature : 0,
    comboLv : 0,
    hitzone : 0,
    hardness : 0,
    unk_0a : 0,
    remaining : 1,
    layer : 0xFFFFFFFF,
    range : { 0, -PIXEL(14), PIXEL(44), PIXEL(44) },
  },
};

static const struct Collision sSonicInstaShieldCollision[1] = {
  {
    kind : DDP,
    faction : FACTION_ALLY,
    special : 0,
    damage : 8,
    atkType : ATK_SABER,
    element : 0,
    nature : 0,
    comboLv : 0,
    hitzone : 0,
    hardness : 0,
    unk_0a : 0,
    remaining : 0,
    layer : 0xFFFFFFFF,
    range : { 0, -PIXEL(14), PIXEL(38), PIXEL(38) },
  },
};

// ============================================================================
// Dynamic Sprite Animation Driver
// ============================================================================
void Sonic_SetAnim(struct Zero* z, u8 animId) {
  if ((animId >= SONIC_ANIM_COUNT) || (animId == SONIC_ANIM_RING)) {
    animId = SONIC_ANIM_IDLE;
  }
  if (gSonic.animId == animId) {
    return;
  }
  gSonic.animId = animId;
  gSonic.animTexture = 0xFF;
  ResetAnimState(&gSonic.motion, ANIM_SEQS[animId]);
  (z->s).spr.sprites = (struct MetaspriteHeader*)ANIM_METAS[animId];
  SetAnimSubID(&gSonic.motion, 0);
}

void Sonic_UpdateAnim(struct Zero* z) {
  u8 animId = gSonic.animId;
  u8 spriteIdx;
  u8 texture;
  struct Sprite* spr = &(z->s).spr;
  const struct MetaspriteHeader* meta;

  if ((animId >= SONIC_ANIM_COUNT) || (animId == SONIC_ANIM_RING)) {
    animId = SONIC_ANIM_IDLE;
    gSonic.animId = animId;
  }

  if (gSonic.motion.table != ANIM_SEQS[animId]) {
    ResetAnimState(&gSonic.motion, ANIM_SEQS[animId]);
    SetAnimSubID(&gSonic.motion, 0);
    gSonic.animTexture = 0xFF;
  }

  StepAnimState(&gSonic.motion);
  spriteIdx = gSonic.motion.table[gSonic.motion.id][gSonic.motion.cmdIdx].param;
  spr->spriteIdx = spriteIdx;

  meta = ANIM_METAS[animId];
  spr->sprites = (struct MetaspriteHeader*)meta;

  texture = meta[spriteIdx].texture;
  if (texture != gSonic.animTexture) {
    gSonic.animTexture = texture;
    RequestGraphicTransfer((void*)&ANIM_GFX[animId][texture], (void*)(((z->s).tileNum) * 32 + 0x10000));
  }

  spr->oam.tileNum = (z->s).tileNum;
  spr->oam.paletteNum = (z->s).palID;

  // Vanilla code and cutscene scripts turn the player by writing X_FLIP
  // (set = facing right). Adopt any change Sonic didn't write himself.
  if ((((z->s).flags & X_FLIP) != 0) != (gSonic.wroteXFlip != 0)) {
    gSonic.facingLeft = (((z->s).flags & X_FLIP) == 0);
  }

  // Apply facing flip (SA1 raw PNG tiles face left, so xflip=TRUE faces right)
  gSonic.wroteXFlip = !gSonic.facingLeft;
  if (gSonic.facingLeft) {
    (z->s).flags &= ~X_FLIP;
    spr->xflip = FALSE;
    spr->oam.xflip = FALSE;
  } else {
    (z->s).flags |= X_FLIP;
    spr->xflip = TRUE;
    spr->oam.xflip = TRUE;
  }

  // Invulnerability flicker
  if ((gSonic.invulnTimer > 0) && (gSonic.state != SM_DEAD)) {
    if ((gSonic.invulnTimer & 2) != 0) {
      (z->s).flags &= ~DISPLAY;
    } else {
      (z->s).flags |= DISPLAY;
    }
  } else {
    (z->s).flags |= DISPLAY;
  }
}

bool8 Sonic_IsAttacking(void) {
  switch (gSonic.state) {
    case SM_JUMP:
    case SM_ROLL:
    case SM_SPINDASH:
    case SM_SOMERSAULT:
    case SM_SLIDE:
    case SM_AIRDASH:
    case SM_INSTASHIELD:
    case SM_HOMING:
    case SM_STOMP:
    case SM_GLIDE:
    case SM_UPPERCUT:
    case SM_HAMMER_JUMP:
    case SM_SWIRL:
      return TRUE;
    case SM_LEAP:  // Amy's dive, or a Flame leap
      return gSonic.comboStep != 0;
    case SM_GROUND_SLIDE:  // Amy's skid after a dive
      return (gSonic.character == CHAR_AMY) && (gSonic.comboStep == 1);
    case SM_FLY:  // Thunder: Tails' tails shock enemies
      return gSonic.thunderFlight;
    default:
      return FALSE;
  }
}

// Copies an attack template to RAM with the chip's element and power applied
static const struct Collision* chipAttack(struct Zero* z, const struct Collision* c, u32 count) {
  u32 i;
  for (i = 0; i < count; i++) {
    gSonic.attackCol[i] = c[i];
  }
  gSonic.attackCol[0].element = Sonic_ChipElement(z);
  if ((z->unk_b4).status.body == BODY_CHIP_PROTO) {
    gSonic.attackCol[0].damage += gSonic.attackCol[0].damage >> 1;
  }
  return gSonic.attackCol;
}

void Sonic_ApplyAttackHitbox(struct Zero* z) {
  if ((gSonic.state == SM_INSTASHIELD) || (gSonic.state == SM_SWIRL) || ((gSonic.state == SM_FLY) && gSonic.thunderFlight)) {
    const struct Collision* c = chipAttack(z, sSonicInstaShieldCollision, 1);
    if (Sonic_HasEx(z, EXSKILL_ID_SWEEP) || ((gSonic.character == CHAR_AMY) && Sonic_HasEx(z, EXSKILL_ID_VSHOT))) {
      // Crawl Shield: bigger Insta-Shield
      gSonic.attackCol[0].range.w += gSonic.attackCol[0].range.w >> 1;
      gSonic.attackCol[0].range.h += gSonic.attackCol[0].range.h >> 1;
    }
    SetDDP(&z->body, c);
  } else if (gSonic.state == SM_HOMING) {
    SetDDP(&z->body, chipAttack(z, sSonicHomingCollision, 1));
  } else if (Sonic_IsAttacking()) {
    SetDDP(&z->body, chipAttack(z, sSonicSpinCollision, 2));
  } else {
    // Use vanilla gZeroCollisions[POSTURE_IDLE] for 100% compatible enemy damage, doors, and NPCs!
    SetDDP(&z->body, &gZeroCollisions[POSTURE_IDLE]);
  }
}

// ============================================================================
// Rock-Solid Sub-Stepped Terrain Collision (Front + Back Wall Pushout!)
// ============================================================================
// ============================================================================
// Ladders as one-way platforms
// ----------------------------------------------------------------------------
// Sonic can't climb, so every ladder metatile (MT_LADDER / MT_LADDER_FLOOR) acts
// as a semi-solid platform: Sonic jumps up through it and lands on its top edge.
// Ladders are 5-17 tiles tall and a jump reaches ~4.5, so each rung must hold
// him. Down+Jump drops through; keep holding Down to fall past further rungs.
// Vanilla pushout results on ladder tiles are discarded and handled here.
// ============================================================================
static bool8 isLadderAttr(metatile_attr_t a) {
  u8 shape = a & 0x0F;
  return ((a & MTATTR_SOFT_PLATFORM) != 0) && ((shape == SHAPE_14) || (shape == SHAPE_15));
}

static metatile_attr_t rawMetatileAttr(s32 x, s32 y) {
  if ((x < 0) || (y < 0)) {
    return 0;
  }
  return MAP_ATTR(&gOverworld.terrain, METACOORD(x), METACOORD(y));
}

// TRUE if a physics object (moving platform, elevator, block...) occupies (x, y).
// Ladder rules never apply there: platforms can carry the same one-way flag.
static bool8 objectAt(s32 x, s32 y) {
  s32 i;
  for (i = 0; i < gOverworld.terrain.objectLen; i++) {
    const struct Hazard* o = &gOverworld.terrain.objects[i];
    if (((u32)(x - o->center.x + o->hw) < ((u32)o->hw << 1)) && ((u32)(y - o->center.y + o->hh) < ((u32)o->hh << 1))) {
      return TRUE;
    }
  }
  return FALSE;
}

// Antlion sand (Twilight Desert pits, scrap heaps): a terrain tile or object
// flagged MTATTR_ANTTRAP that the player sinks into instead of standing on
static metatile_attr_t sandAt(s32 x, s32 y) {
  s32 i;
  metatile_attr_t a = GetGroundMetatileAttr(x, y);
  if (a & MTATTR_ANTTRAP) {
    return a;
  }
  for (i = 0; i < gOverworld.terrain.objectLen; i++) {
    const struct Hazard* o = &gOverworld.terrain.objects[i];
    if ((o->attr & MTATTR_ANTTRAP) && ((u32)(x - o->center.x + o->hw) < ((u32)o->hw << 1)) &&
        ((u32)(y - o->center.y + o->hh) < ((u32)o->hh << 1))) {
      return o->attr;
    }
  }
  return 0;
}

// A ladder is a ladder tile in the terrain map with no object over it
static bool8 isLadderAt(s32 x, s32 y) {
  // y is usually Sonic's feet, which pushout leaves just above an object's top
  return isLadderAttr(rawMetatileAttr(x, y)) && !objectAt(x, y) && !objectAt(x, y + PIXEL(2));
}

// TRUE if Sonic's feet rest exactly on the top edge of a ladder tile
static bool8 isOnLadderTop(struct Zero* z) {
  s32 y = (z->s).coord.y;
  if ((y & 0xFFF) != 0) {
    return FALSE;
  }
  return isLadderAt((z->s).coord.x, y);
}

// After falling from prevY to the current Y, snap onto a ladder rung that was crossed
static metatile_attr_t landOnLadder(struct Zero* z, s32 prevY) {
  s32 y = (z->s).coord.y;
  s32 top = y & ~0xFFF;
  metatile_attr_t a;
  if (gSonic.ladderDrop || (prevY > top) || (y < top)) {
    return 0;
  }
  a = rawMetatileAttr((z->s).coord.x, top);
  if (!isLadderAt((z->s).coord.x, top)) {
    return 0;
  }
  (z->s).coord.y = top;
  return a;
}

static metatile_attr_t floorPushout(struct Zero* z, const struct Rect* range) {
  s32 y = (z->s).coord.y;
  metatile_attr_t a = PushoutByFloor1(z, range, TRUE);
  metatile_attr_t sand = sandAt((z->s).coord.x, (z->s).coord.y);
  if (sand & MTATTR_ANTTRAP) {
    // Antlion sand: vanilla pushout lets the player sink in, and the trap then
    // drags Sonic under. Sonic stands on the sand's surface like solid ground.
    s32 top = (z->s).coord.y & ~0xFFF;
    while (sandAt((z->s).coord.x, top - 1) & MTATTR_ANTTRAP) {
      top -= 0x1000;
    }
    (z->s).coord.y = top - 1;
    return (sand & ~MTATTR_ANTTRAP) | SHAPE_BLOCK;
  }
  // pushout leaves the feet 1 subpixel above the tile it hit: probe that tile
  if (isLadderAttr(a) && isLadderAt((z->s).coord.x, (z->s).coord.y + 1)) {
    (z->s).coord.y = y;
    return 0;
  }
  return a;
}

static metatile_attr_t ceilingPushout(struct Zero* z, const struct Rect* range) {
  s32 y = (z->s).coord.y;
  metatile_attr_t a = PushoutByCeiling(z, range, TRUE);
  if (isLadderAttr(a) && !objectAt((z->s).coord.x, (z->s).coord.y - PIXEL(24))) {
    (z->s).coord.y = y;
    return 0;
  }
  return a;
}

static metatile_attr_t wallPushout(struct Zero* z, const struct Rect* range, bool8 back) {
  s32 x = (z->s).coord.x;
  metatile_attr_t a = PushoutWallX(z, range, back);
  if (isLadderAttr(a) && !objectAt((z->s).coord.x, (z->s).coord.y - PIXEL(12))) {
    (z->s).coord.x = x;
    return 0;
  }
  return a;
}

static metatile_attr_t pushoutBothWalls(struct Zero* z, const struct Rect* range) {
  metatile_attr_t a1 = wallPushout(z, range, FALSE);  // Front wall!
  metatile_attr_t a2 = wallPushout(z, range, TRUE);   // Back wall!
  return (a1 != 0) ? a1 : a2;
}

static metatile_attr_t sonicMoveX(struct Zero* z, s32 dx, const struct Rect* range) {
  s32 rem = dx;
  metatile_attr_t hit = 0;

  if (rem == 0) {
    return pushoutBothWalls(z, range);
  }

  while (rem != 0) {
    s32 step = rem;
    if (step > PIXEL(3)) step = PIXEL(3);
    else if (step < -PIXEL(3)) step = -PIXEL(3);

    (z->s).coord.x += step;
    rem -= step;

    hit = pushoutBothWalls(z, range);
    if (hit != 0) {
      break;
    }
  }
  return hit;
}

static metatile_attr_t sonicMoveY(struct Zero* z, s32 dy, const struct Rect* range) {
  s32 rem = dy;
  metatile_attr_t hit = 0;

  while (rem != 0) {
    s32 step = rem;
    if (step > PIXEL(4)) step = PIXEL(4);
    else if (step < -PIXEL(4)) step = -PIXEL(4);

    (z->s).coord.y += step;
    rem -= step;

    if (step < 0) {
      hit = ceilingPushout(z, range);
      if (hit != 0) {
        break;
      }
    } else {
      hit = floorPushout(z, range);
      if (hit == 0) {
        hit = landOnLadder(z, (z->s).coord.y - step);
      }
      if (hit != 0) {
        break;
      }
    }
  }
  return hit;
}

// ============================================================================
// Homing Attack Target Search
// ============================================================================
static struct Entity* findHomingTarget(struct Zero* z) {
  struct Hitbox* hb;
  struct Entity* best = NULL;
  s32 bestDistSq = 0x7FFFFFFF;
  s32 zx = (z->s).coord.x;
  s32 zy = (z->s).coord.y - PIXEL(14);
  s32 dir = gSonic.facingLeft ? -1 : 1;
  s32 range = Sonic_HasEx(z, EXSKILL_ID_VSHOT) ? (SONIC_HOMING_RANGE * 3 / 2) : SONIC_HOMING_RANGE;  // V-Shot

  for (hb = gCollisionManager.list[DRP][FACTION_ENEMY]; hb != NULL; hb = hb->next) {
    struct Body* b = hb->body;
    struct Entity* e;
    s32 dx;
    s32 dy;
    s32 distSq;

    if ((b == NULL) || (b->parent == NULL) || (b->hp <= 0)) {
      continue;
    }
    e = (struct Entity*)b->parent;
    dx = hb->c.x - zx;
    dy = hb->c.y - zy;

    if ((dx * dir) < -PIXEL(16)) {
      continue;
    }
    if ((dx > range) || (dx < -range)) {
      continue;
    }
    if ((dy > range) || (dy < -range)) {
      continue;
    }

    dx >>= 8;
    dy >>= 8;
    distSq = dx * dx + dy * dy;
    if (distSq < bestDistSq) {
      bestDistSq = distSq;
      best = e;
    }
  }
  return best;
}

static s32 isqrt32(s32 n) {
  s32 x = n;
  s32 y;
  if (n <= 0) return 1;
  y = (x + 1) >> 1;
  while (y < x) {
    x = y;
    y = (x + n / x) >> 1;
  }
  return (x > 0) ? x : 1;
}

// ============================================================================
// Init
// ============================================================================
void Sonic_Init(struct Zero* z) {
  bool8 wasDead = (gSonic.state == SM_DEAD);

  gSonic.groundSpeed = 0;
  gSonic.state = SM_IDLE;
  gSonic.animId = 0xFF;
  gSonic.prevAnimId = 0xFF;
  gSonic.animTexture = 0xFF;
  gSonic.spindashRev = 0;
  gSonic.comboStep = 0;
  gSonic.actionTimer = 0;
  gSonic.airActionUsed = FALSE;
  gSonic.jumpHeld = FALSE;
  gSonic.facingLeft = FALSE;
  gSonic.homingTarget = NULL;
  gSonic.deadTimer = 0;
  gSonic.ladderDrop = FALSE;
  gSonic.homingGrace = 0;
  gSonic.onRingBox = FALSE;
  gSonic.wroteXFlip = TRUE;
  gSonic.invulnTimer = 0;
  gSonic.hitBounceTimer = 0;
  gSonic.stageTimerFrames = 0;
  Sonic_ResetStageObjects();

  if (!gSonic.initialized) {
    gSonic.initialized = TRUE;
    gSonic.score = 0;
    Sonic_ResetStageState();
    gSonic.rings = Sonic_StartRings(z);
  } else if (wasDead || (gSonic.rings < Sonic_StartRings(z))) {
    // Always spawn with at least the starting Rings
    gSonic.rings = Sonic_StartRings(z);
    gSonic.nextExtraLifeRings = 100;
  }

  LoadZeroPalette(&z->s, 0);
  Sonic_SetAnim(z, SONIC_ANIM_IDLE);
  Sonic_ApplyAttackHitbox(z);
  Sonic_UpdateAnim(z);
}

// ============================================================================
// Helpers: Terrain & Slope
// ============================================================================
static s32 getSlopeGravity(struct Zero* z) {
  s32 x = (z->s).coord.x;
  s32 y = (z->s).coord.y;
  s32 yL = FUN_0800a05c(x - PIXEL(6), y);
  s32 yR = FUN_0800a05c(x + PIXEL(6), y);
  s32 diff = yR - yL;

  if ((diff > PIXEL(10)) || (diff < -PIXEL(10))) {
    return 0;
  }
  if ((diff < PIXEL(1)) && (diff > -PIXEL(1))) {
    return 0;
  }
  return (diff * SONIC_SLOPE_FACTOR) / PIXEL(12);
}

static bool8 isUnderwater(struct Zero* z) {
  if (Sonic_HasFoot(z, FOOT_CHIP_SPLASH)) {
    return FALSE;  // Splash/Frog: full speed and jump under water
  }
  return (gOverworld.sea < ((z->s).coord.y - PIXEL(12))) ? TRUE : FALSE;
}

static void startJump(struct Zero* z) {
  bool8 uw = isUnderwater(z);
  gSonic.state = SM_JUMP;
  gSonic.spindashRev = 0;
  gSonic.comboStep = 0;
  gSonic.airActionUsed = FALSE;
  gSonic.jumpHeld = TRUE;
  gSonic.homingTarget = NULL;
  (z->s).d.x = gSonic.groundSpeed;
  (z->s).d.y = uw ? SONIC_JUMP_FORCE_UW : SONIC_JUMP_FORCE;
  if ((z->unk_b4).status.body == BODY_CHIP_LIGHT) {
    (z->s).d.y += (z->s).d.y >> 3;  // Light body: higher jump
  }
  (z->s).mode[1] = ZERO_AIR;
  (z->s).mode[2] = 0;
  Sonic_PlaySfx(SONIC_SFX_JUMP);
}

// Knuckles' uppercut (SA1 sub_8048B38): 2.0 up and 2.0 forward. Flame: twice as high.
static void startUppercut(struct Zero* z) {
  startJump(z);
  (z->s).d.x = gSonic.groundSpeed + (gSonic.facingLeft ? -0x0200 : 0x0200);
  (z->s).d.y = Sonic_HasBody(z, BODY_CHIP_FLAME) ? -0x0400 : -0x0200;
  gSonic.state = SM_UPPERCUT;
  gSonic.airActionUsed = TRUE;
  gSonic.jumpHeld = FALSE;
  Sonic_PlaySfx(SONIC_SFX_SPINDASH);
}

// Amy's hammer jump (SA1 Player_Amy_8049370): 6.0 straight up. Thunder or Split Heavens: higher.
static void startHammerJump(struct Zero* z, bool8 high) {
  startJump(z);
  (z->s).d.y = SONIC_HAMMER_JUMP_VY;
  if (high || Sonic_HasBody(z, BODY_CHIP_THUNDER)) {
    (z->s).d.y += (z->s).d.y >> 2;
  }
  gSonic.state = SM_HAMMER_JUMP;
  gSonic.jumpHeld = FALSE;
  gSonic.airActionUsed = TRUE;
}

// Amy's spin dash (SA1 Player_TryJump, Down+A): a low leap forward, 4.0 along and 1.25 up.
// Flame: a faster leap that attacks (comboStep 2); Throw Blade: 25% faster.
static void startLeap(struct Zero* z) {
  s32 speed = SONIC_LEAP_SPEED;
  bool8 flame = Sonic_HasBody(z, BODY_CHIP_FLAME);
  if (flame) speed += speed >> 1;
  if (Sonic_HasEx(z, EXSKILL_ID_THROW)) speed += speed >> 2;
  startJump(z);
  (z->s).d.x = gSonic.groundSpeed + (gSonic.facingLeft ? -speed : speed);
  (z->s).d.y = SONIC_LEAP_VY;
  gSonic.state = SM_LEAP;
  gSonic.comboStep = flame ? 2 : 0;
  gSonic.jumpHeld = FALSE;
  gSonic.airActionUsed = TRUE;
}

// ============================================================================
// Ground State Update (Exact SA1 Momentum, Braking, Roll, Spin Dash, Combo)
// ============================================================================
static void updateGround(struct Zero* z, u16 held, u16 pressed) {
  const struct Rect* range;
  s32 slopeAccel;
  s32 maxSpd = SONIC_MAX_SPEED;
  s32 accel = SONIC_ACCEL;
  s32 decel = SONIC_DECEL;
  s32 fric = SONIC_FRICTION;
  metatile_attr_t floorAttr;
  metatile_attr_t wallAttr;
  bool8 left = (held & DPAD_LEFT) != 0;
  bool8 right = (held & DPAD_RIGHT) != 0;
  bool8 down = (held & DPAD_DOWN) != 0;
  bool8 jumpPressed = (pressed & A_BUTTON) != 0;
  bool8 atkPressed = (pressed & (B_BUTTON | R_BUTTON)) != 0;
  u8 prevState = gSonic.state;

  if (isUnderwater(z)) {
    maxSpd = 0x0300;
    accel = 0x0004;
    decel = 0x0030;
    fric = 0x0004;
  }

  if (Sonic_QuickFeet(z)) {
    maxSpd += maxSpd >> 2;
    accel += accel >> 1;
  }
  if (Sonic_HasEx(z, EXSKILL_ID_GALE)) {
    maxSpd += maxSpd >> 2;  // Gale Attack: higher top speed
  }

  gSonic.enemyChain = 0;
  gSonic.airActionUsed = FALSE;
  gSonic.airActionDouble = FALSE;
  gSonic.homingTarget = NULL;

  // Down+Jump on a ladder: drop through it (takes priority over starting a Spin Dash)
  if (down && jumpPressed && (gSonic.state != SM_SPINDASH) && isOnLadderTop(z)) {
    gSonic.ladderDrop = TRUE;
    gSonic.ladderDropY = (z->s).coord.y;
    gSonic.state = SM_FALL;
    gSonic.jumpHeld = FALSE;
    gSonic.spindashRev = 0;
    (z->s).coord.y += PIXEL(1);
    (z->s).d.x = gSonic.groundSpeed;
    (z->s).d.y = 0;
    (z->s).mode[1] = ZERO_AIR;
    (z->s).mode[2] = 0;
    return;
  }

  // 1. Spin Dash Charging State
  if (gSonic.state == SM_SPINDASH) {
    if (!down) {
      u8 idx = gSonic.spindashRev;
      s32 launch;
      if (idx > 8) idx = 8;
      launch = sSpinDashSpeeds[idx];
      if (Sonic_HasEx(z, EXSKILL_ID_THROW)) {
        launch += launch >> 2;  // Throw Blade: stronger Spin Dash
      }
      gSonic.groundSpeed = gSonic.facingLeft ? -launch : launch;
      gSonic.state = SM_ROLL;
      gSonic.spindashRev = 0;
      Sonic_PlaySfx(SONIC_SFX_SPINDASH);
    } else {
      if (jumpPressed || atkPressed) {
        if (gSonic.spindashRev < 8) {
          gSonic.spindashRev += Sonic_HasHead(z, HEAD_CHIP_QKCHARGE) ? 4 : 2;
          if (gSonic.spindashRev > 8) gSonic.spindashRev = 8;
        }
        Sonic_PlaySfx(SONIC_SFX_SPINDASH_REV);
      }
      gSonic.groundSpeed = 0;
    }
    goto apply_ground_motion;
  }

  // 2. SA1 ground attacks: Sonic's somersault -> slide, Tails' tail swipe, Knuckles' punch
  //    combo (two punches then an uppercut), Amy's hammer (a second swing if B is pressed again)
  if ((gSonic.state == SM_SOMERSAULT) || (gSonic.state == SM_SLIDE)) {
    s32 stepDecel = (gSonic.state == SM_SLIDE) ? 0x0020 : 0x0008;
    if (gSonic.character == CHAR_TAILS) stepDecel = SONIC_DECEL >> 1;
    else if (gSonic.character != CHAR_SONIC) stepDecel = SONIC_DECEL;
    if (gSonic.groundSpeed > 0) {
      gSonic.groundSpeed -= stepDecel;
      if (gSonic.groundSpeed < 0) gSonic.groundSpeed = 0;
    } else if (gSonic.groundSpeed < 0) {
      gSonic.groundSpeed += stepDecel;
      if (gSonic.groundSpeed > 0) gSonic.groundSpeed = 0;
    }

    if (jumpPressed) {
      startJump(z);
      return;
    }
    if (gSonic.character == CHAR_SONIC) {
      if ((gSonic.state == SM_SOMERSAULT) && atkPressed && (gSonic.comboStep < 2)) {
        gSonic.state = SM_SLIDE;
        gSonic.comboStep = 2;
        gSonic.actionTimer = SONIC_SLIDE_TIME;
        gSonic.groundSpeed = gSonic.facingLeft ? -0x0380 : 0x0380;
        Sonic_PlaySfx(SONIC_SFX_SPIN);
        goto apply_ground_motion;
      }
    } else if (atkPressed && (gSonic.character != CHAR_TAILS)) {
      gSonic.comboQueued = TRUE;
    }
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
    }
    if ((gSonic.actionTimer == 0) && gSonic.comboQueued) {
      gSonic.comboQueued = FALSE;
      if ((gSonic.character == CHAR_KNUCKLES) && (gSonic.comboStep >= 2)) {
        startUppercut(z);
        return;
      }
      if ((gSonic.comboStep < 2) ||
          ((gSonic.character == CHAR_AMY) && (gSonic.comboStep < 3) && Sonic_HasEx(z, EXSKILL_ID_THOUSAND))) {
        gSonic.comboStep++;
        gSonic.state = (gSonic.character == CHAR_KNUCKLES) ? SM_SLIDE : SM_SOMERSAULT;
        gSonic.actionTimer = (gSonic.character == CHAR_KNUCKLES) ? SONIC_PUNCH_TIME : SONIC_HAMMER_TIME;
        gSonic.animId = SONIC_ANIM_COUNT;  // replay the swing
        Sonic_PlaySfx(SONIC_SFX_SPIN);
        goto apply_ground_motion;
      }
    }
    if ((gSonic.actionTimer == 0) || ((gSonic.character == CHAR_SONIC) && (gSonic.groundSpeed == 0))) {
      gSonic.state = SM_IDLE;
      gSonic.comboStep = 0;
      gSonic.comboQueued = FALSE;
    }
    goto apply_ground_motion;
  }

  // Knuckles sliding on after a glide while A is held, Amy skidding after her dive
  if (gSonic.state == SM_GROUND_SLIDE) {
    if (gSonic.groundSpeed > 0) {
      gSonic.groundSpeed -= SONIC_GLIDE_SLIDE_DECEL;
      if (gSonic.groundSpeed < 0) gSonic.groundSpeed = 0;
    } else if (gSonic.groundSpeed < 0) {
      gSonic.groundSpeed += SONIC_GLIDE_SLIDE_DECEL;
      if (gSonic.groundSpeed > 0) gSonic.groundSpeed = 0;
    }
    if ((gSonic.groundSpeed == 0) || ((gSonic.character == CHAR_KNUCKLES) && ((held & A_BUTTON) == 0))) {
      gSonic.state = SM_IDLE;
      gSonic.comboStep = 0;
      gSonic.groundSpeed = 0;
    }
    goto apply_ground_motion;
  }

  // 3. Rolling State
  if (gSonic.state == SM_ROLL) {
    if (jumpPressed) {
      startJump(z);
      return;
    }

    slopeAccel = getSlopeGravity(z);
    if (slopeAccel != 0) {
      if ((slopeAccel > 0) == (gSonic.groundSpeed >= 0)) {
        gSonic.groundSpeed += (slopeAccel * 5) / 2;
      } else {
        gSonic.groundSpeed += slopeAccel;
      }
    }

    if (gSonic.groundSpeed > 0) {
      if (left) {
        gSonic.groundSpeed -= SONIC_ROLL_DECEL;
      } else {
        gSonic.groundSpeed -= SONIC_ROLL_FRICTION;
      }
      if (gSonic.groundSpeed < 0) gSonic.groundSpeed = 0;
    } else if (gSonic.groundSpeed < 0) {
      if (right) {
        gSonic.groundSpeed += SONIC_ROLL_DECEL;
      } else {
        gSonic.groundSpeed += SONIC_ROLL_FRICTION;
      }
      if (gSonic.groundSpeed > 0) gSonic.groundSpeed = 0;
    }

    if (gSonic.groundSpeed > SONIC_TOP_SPEED) gSonic.groundSpeed = SONIC_TOP_SPEED;
    if (gSonic.groundSpeed < -SONIC_TOP_SPEED) gSonic.groundSpeed = -SONIC_TOP_SPEED;

    if ((gSonic.groundSpeed < SONIC_ROLL_MIN_SPEED) && (gSonic.groundSpeed > -SONIC_ROLL_MIN_SPEED)) {
      gSonic.state = down ? SM_CROUCH : SM_IDLE;
    }
    goto apply_ground_motion;
  }

  // 4. Crouching State
  if (gSonic.state == SM_CROUCH) {
    if (atkPressed && (gSonic.character == CHAR_AMY)) {
      startHammerJump(z, FALSE);  // Down+B: she is crouching by then
      return;
    }
    if (jumpPressed && (gSonic.character == CHAR_AMY)) {
      startLeap(z);
      return;
    }
    if (jumpPressed) {
      gSonic.state = SM_SPINDASH;
      gSonic.spindashRev = Sonic_HasHead(z, 1) ? 8 : 2;  // Auto Charge head chip
      gSonic.groundSpeed = 0;
      Sonic_PlaySfx(SONIC_SFX_SPINDASH_REV);
      goto apply_ground_motion;
    }
    if (!down) {
      gSonic.state = SM_IDLE;
    }
    gSonic.groundSpeed = 0;
    goto apply_ground_motion;
  }

  // 5. Normal Ground Movement
  if (jumpPressed && down && (gSonic.character == CHAR_AMY)) {
    startLeap(z);
    return;
  }
  if (jumpPressed) {
    startJump(z);
    return;
  }

  if (atkPressed && down && (gSonic.character == CHAR_AMY)) {
    startHammerJump(z, FALSE);
    return;
  }

  if (atkPressed && ((held & DPAD_UP) != 0) && Sonic_HasEx(z, EXSKILL_ID_SPLIT)) {
    // Split Heavens: Knuckles uppercuts at once, Amy hammer-jumps higher, others Rising Spin
    if (gSonic.character == CHAR_KNUCKLES) {
      startUppercut(z);
      return;
    }
    if (gSonic.character == CHAR_AMY) {
      startHammerJump(z, TRUE);
      return;
    }
    // Rising Spin, a high attacking jump
    startJump(z);
    (z->s).d.y = (SONIC_JUMP_FORCE * 3) / 2;
    gSonic.jumpHeld = FALSE;
    return;
  }

  if (atkPressed) {
    gSonic.state = SM_SOMERSAULT;
    gSonic.comboStep = 1;
    gSonic.comboQueued = FALSE;
    switch (gSonic.character) {
      case CHAR_TAILS:  // tail swipe: keeps his speed
        gSonic.actionTimer = 18;
        break;
      case CHAR_KNUCKLES:  // SA1 sub_8048ADC: a dashing punch, +3.0
        gSonic.actionTimer = SONIC_PUNCH_TIME;
        {
          s32 dash = Sonic_HasEx(z, EXSKILL_ID_VSHOT) ? 0x0480 : 0x0300;  // V-Shot: a longer dashing punch
          gSonic.groundSpeed += gSonic.facingLeft ? -dash : dash;
        }
        break;
      case CHAR_AMY:
        gSonic.actionTimer = SONIC_HAMMER_TIME;
        break;
      default:
        gSonic.actionTimer = SONIC_SOMERSAULT_TIME;
        gSonic.groundSpeed = gSonic.facingLeft ? -0x0300 : 0x0300;
        break;
    }
    Sonic_PlaySfx((gSonic.character == CHAR_TAILS) ? SONIC_SFX_TAIL_SWIPE : SONIC_SFX_SPIN);
    goto apply_ground_motion;
  }

  if (down) {
    if (gSonic.character == CHAR_AMY) {
      // Amy cannot roll: she only crouches once she has stopped
      if (gSonic.groundSpeed == 0) {
        gSonic.state = SM_CROUCH;
        goto apply_ground_motion;
      }
    } else if ((gSonic.groundSpeed >= SONIC_ROLL_MIN_SPEED) || (gSonic.groundSpeed <= -SONIC_ROLL_MIN_SPEED)) {
      gSonic.state = SM_ROLL;
      Sonic_PlaySfx(SONIC_SFX_SPIN);
      goto apply_ground_motion;
    } else {
      gSonic.state = SM_CROUCH;
      gSonic.groundSpeed = 0;
      goto apply_ground_motion;
    }
  }

  slopeAccel = getSlopeGravity(z);
  gSonic.groundSpeed += slopeAccel;

  if (left && !right) {
    if (gSonic.groundSpeed > 0) {
      gSonic.groundSpeed -= decel;
      if (gSonic.groundSpeed < 0) {
        gSonic.groundSpeed = -decel;
      }
      if (gSonic.groundSpeed >= SONIC_BRAKE_MIN_SPEED) {
        gSonic.state = SM_BRAKE;
        if (prevState != SM_BRAKE) {
          Sonic_PlaySfx(SONIC_SFX_BRAKE);
        }
      }
    } else {
      gSonic.facingLeft = TRUE;
      if (gSonic.groundSpeed > -maxSpd) {
        gSonic.groundSpeed -= accel;
        if (gSonic.groundSpeed < -maxSpd) {
          gSonic.groundSpeed = -maxSpd;
        }
      }
      gSonic.state = (gSonic.groundSpeed <= -SONIC_RUN_ANIM_SPEED) ? SM_RUN : SM_WALK;
    }
  } else if (right && !left) {
    if (gSonic.groundSpeed < 0) {
      gSonic.groundSpeed += decel;
      if (gSonic.groundSpeed > 0) {
        gSonic.groundSpeed = decel;
      }
      if (gSonic.groundSpeed <= -SONIC_BRAKE_MIN_SPEED) {
        gSonic.state = SM_BRAKE;
        if (prevState != SM_BRAKE) {
          Sonic_PlaySfx(SONIC_SFX_BRAKE);
        }
      }
    } else {
      gSonic.facingLeft = FALSE;
      if (gSonic.groundSpeed < maxSpd) {
        gSonic.groundSpeed += accel;
        if (gSonic.groundSpeed > maxSpd) {
          gSonic.groundSpeed = maxSpd;
        }
      }
      gSonic.state = (gSonic.groundSpeed >= SONIC_RUN_ANIM_SPEED) ? SM_RUN : SM_WALK;
    }
  } else {
    if (gSonic.groundSpeed > 0) {
      gSonic.groundSpeed -= fric;
      if (gSonic.groundSpeed < 0) gSonic.groundSpeed = 0;
    } else if (gSonic.groundSpeed < 0) {
      gSonic.groundSpeed += fric;
      if (gSonic.groundSpeed > 0) gSonic.groundSpeed = 0;
    }
    if (gSonic.groundSpeed == 0) {
      gSonic.state = SM_IDLE;
    } else if ((gSonic.groundSpeed >= SONIC_RUN_ANIM_SPEED) || (gSonic.groundSpeed <= -SONIC_RUN_ANIM_SPEED)) {
      gSonic.state = SM_RUN;
    } else {
      gSonic.state = SM_WALK;
    }
  }

  if (gSonic.groundSpeed > SONIC_TOP_SPEED) gSonic.groundSpeed = SONIC_TOP_SPEED;
  if (gSonic.groundSpeed < -SONIC_TOP_SPEED) gSonic.groundSpeed = -SONIC_TOP_SPEED;

apply_ground_motion:
  range = ((gSonic.state == SM_ROLL) || (gSonic.state == SM_CROUCH) || (gSonic.state == SM_SPINDASH) ||
           (gSonic.state == SM_SLIDE) || (gSonic.state == SM_GROUND_SLIDE))
              ? &sSonicCurlRange
              : &sSonicStandRange;

  (z->s).d.x = gSonic.groundSpeed;
  (z->s).d.y = 0;

  // Sub-stepped front + back wall collision!
  wallAttr = sonicMoveX(z, (z->s).d.x, range);
  if (wallAttr != 0) {
    gSonic.groundSpeed = 0;
    (z->s).d.x = 0;
    if (gSonic.state == SM_ROLL) {
      gSonic.state = SM_IDLE;
    }
  }

  // Floor adhesion (step down slopes up to 6px, otherwise enter air)
  (z->s).coord.y += PIXEL(6);
  floorAttr = floorPushout(z, range);
  if (floorAttr == 0) {
    (z->s).coord.y -= PIXEL(6);
    if (isOnLadderTop(z)) {
      floorAttr = rawMetatileAttr((z->s).coord.x, (z->s).coord.y);
    } else if (gSonic.onRingBox) {
      floorAttr = SHAPE_BLOCK;
    }
  }
  if (floorAttr == 0) {
    (z->s).d.x = gSonic.groundSpeed;
    (z->s).d.y = 0;
    gSonic.state = (gSonic.state == SM_ROLL) ? SM_JUMP : SM_FALL;
    gSonic.jumpHeld = FALSE;
    (z->s).mode[1] = ZERO_AIR;
    (z->s).mode[2] = 0;
  } else {
    z->isGround = TRUE;
    (z->s).mode[1] = ZERO_GROUND;
  }
}

// ============================================================================
// Air State Update (SA1 Air Physics, Homing Attack, Air Dash, Wall Kick)
// ============================================================================
static void updateAir(struct Zero* z, u16 held, u16 pressed) {
  const struct Rect* range;
  s32 grav = isUnderwater(z) ? SONIC_GRAVITY_UW : SONIC_GRAVITY;
  s32 airAccel = isUnderwater(z) ? (SONIC_AIR_ACCEL >> 1) : SONIC_AIR_ACCEL;
  s32 maxAirX = isUnderwater(z) ? 0x0300 : (Sonic_QuickFeet(z) ? (SONIC_MAX_SPEED + (SONIC_MAX_SPEED >> 2)) : SONIC_MAX_SPEED);
  s32 jumpCut = isUnderwater(z) ? SONIC_JUMP_CUT_UW : SONIC_JUMP_CUT;
  metatile_attr_t floorAttr;
  metatile_attr_t wallAttr;
  metatile_attr_t yHit;
  bool8 left = (held & DPAD_LEFT) != 0;
  bool8 right = (held & DPAD_RIGHT) != 0;
  bool8 jumpPressed = (pressed & A_BUTTON) != 0;
  bool8 jumpHeld = (held & A_BUTTON) != 0;
  bool8 airDashPressed = (pressed & (B_BUTTON | R_BUTTON)) != 0;

  if (IsElfUsed(z, ELF_KWAPPA)) {
    grav -= grav >> 2;  // Kwappa: floatier jumps
  }

  // 1. Hurt Knockback Arc
  if (gSonic.state == SM_HURT) {
    sonicMoveX(z, (z->s).d.x, &sSonicStandRange);
    (z->s).d.y += SONIC_HURT_GRAVITY;
    if ((z->s).d.y > 0x0600) (z->s).d.y = 0x0600;
    yHit = sonicMoveY(z, (z->s).d.y, &sSonicStandRange);
    if (yHit != 0) {
      if ((z->s).d.y < 0) {
        (z->s).d.y = 0;
      } else {
        gSonic.state = SM_IDLE;
        gSonic.groundSpeed = 0;
        (z->s).d.x = 0;
        (z->s).d.y = 0;
        (z->s).mode[1] = ZERO_GROUND;
        z->isGround = TRUE;
      }
    }
    return;
  }

  // 2. Sonic Homing Attack Rocket!
  if (gSonic.state == SM_HOMING) {
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
    }
    if ((gSonic.homingTarget != NULL) && (gSonic.actionTimer > 0)) {
      s32 tx = gSonic.homingTarget->coord.x;
      s32 ty = gSonic.homingTarget->coord.y - PIXEL(12);
      s32 dx = tx - (z->s).coord.x;
      s32 dy = ty - ((z->s).coord.y - PIXEL(14));
      s32 distPx = isqrt32((dx >> 8) * (dx >> 8) + (dy >> 8) * (dy >> 8));
      if (distPx > 2) {
        s32 spd = Sonic_HasEx(z, EXSKILL_ID_THOUSAND) ? (SONIC_HOMING_SPEED * 3 / 2) : SONIC_HOMING_SPEED;
        (z->s).d.x = ((dx >> 8) * spd) / distPx;
        (z->s).d.y = ((dy >> 8) * spd) / distPx;
        gSonic.facingLeft = (dx < 0);
      }
    }
    if (gSonic.actionTimer == 0) {
      gSonic.state = SM_JUMP;
      gSonic.homingTarget = NULL;
      gSonic.homingGrace = SONIC_HOMING_GRACE;
      (z->s).d.x = (z->s).d.x >> 1;
      (z->s).d.y = 0;
    }
    goto apply_air_motion;
  }

  // Ice Stomp: straight down until landing
  if (gSonic.state == SM_STOMP) {
    (z->s).d.x = 0;
    (z->s).d.y = SONIC_STOMP_SPEED;
    goto apply_air_motion;
  }

  // 3. SA1 Air Dash
  if (gSonic.state == SM_AIRDASH) {
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
      (z->s).d.y = 0;
    } else {
      gSonic.state = SM_JUMP;
    }
    goto apply_air_motion;
  }

  // 4. SA1 Insta-Shield timer (also Amy's air hammer and hammer swirl)
  if ((gSonic.state == SM_INSTASHIELD) || (gSonic.state == SM_SWIRL)) {
    if (gSonic.state == SM_SWIRL) {
      (z->s).d.x = 0;
    }
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
    } else {
      gSonic.state = (gSonic.state == SM_SWIRL) ? SM_FALL : SM_JUMP;
    }
  }

  // Knuckles' uppercut ends at the top of its arc
  if ((gSonic.state == SM_UPPERCUT) && ((z->s).d.y >= 0)) {
    gSonic.state = SM_FALL;
  }

  // Amy's leap: B dives (SA1 Player_Amy_80495F0); landing then skids along the ground
  if ((gSonic.state == SM_LEAP) && (gSonic.comboStep != 1) && airDashPressed) {
    gSonic.comboStep = 1;
    Sonic_PlaySfx(SONIC_SFX_SPIN);
  }

  // Tails: flight (SA1 Player_Tails_8047A3C). A flap lifts him by 24/256 a frame for up to
  // 30 frames; otherwise he sinks at 8/256. The flight time ticks every other frame; once it
  // runs out he can no longer flap and sinks tired.
  gSonic.thunderFlight = (gSonic.state == SM_FLY) && Sonic_HasBody(z, BODY_CHIP_THUNDER);
  if (gSonic.state == SM_FLY) {
    // V-Shot: the flight time ticks every third frame instead (12 seconds)
    if ((Sonic_HasEx(z, EXSKILL_ID_VSHOT) ? ((gSonic.hudFlashFrame % 3) == 0) : ((gSonic.hudFlashFrame & 1) != 0)) &&
        (gSonic.actionTimer > 0)) {
      gSonic.actionTimer--;
    }
    if (gSonic.comboStep != 1) {
      if ((z->s).d.y >= SONIC_FLY_LIFT_MIN) {
        (z->s).d.y -= SONIC_FLY_LIFT;
        if (++gSonic.comboStep >= 32) gSonic.comboStep = 1;
      } else {
        gSonic.comboStep = 1;
      }
    } else {
      if (jumpPressed && ((z->s).d.y >= SONIC_FLY_LIFT_MIN) && (gSonic.actionTimer > 0)) {
        gSonic.comboStep = 2;
        Sonic_PlaySfx(SONIC_SFX_TAIL_SWIPE);
      }
      (z->s).d.y += SONIC_FLY_GRAVITY;
    }
    if (Sonic_HasEx(z, EXSKILL_ID_THOUSAND)) {
      // Thousand Slash: faster flight
      maxAirX += maxAirX >> 1;
      airAccel <<= 1;
    }
    if (left && !right) {
      gSonic.facingLeft = TRUE;
      if ((z->s).d.x > -maxAirX) (z->s).d.x -= airAccel;
    } else if (right && !left) {
      gSonic.facingLeft = FALSE;
      if ((z->s).d.x < maxAirX) (z->s).d.x += airAccel;
    }
    goto apply_air_motion;
  }

  // Knuckles: glide while A is held (SA1 sub_8048980). He speeds up slowly, eases to a 0.5
  // fall, and turns round in an arc: actionTimer is the turn (0 = right, SONIC_GLIDE_TURN = left)
  // and groundSpeed the glide speed. Gliding into a wall grabs it (apply_air_motion).
  if (gSonic.state == SM_GLIDE) {
    if (!jumpHeld) {
      gSonic.state = SM_FALL;
    } else {
      s32 speed = gSonic.groundSpeed;
      u8 turn = gSonic.actionTimer;
      if (left && !right) gSonic.facingLeft = TRUE;
      else if (right && !left) gSonic.facingLeft = FALSE;
      if (gSonic.facingLeft) {
        if (turn < SONIC_GLIDE_TURN) turn++;
      } else if (turn > 0) {
        turn--;
      }
      if (speed < SONIC_GLIDE_START) {
        speed += 0x0006;
      } else if ((speed < SONIC_GLIDE_SPEED_MAX) && ((turn == 0) || (turn == SONIC_GLIDE_TURN))) {
        speed += Sonic_HasEx(z, EXSKILL_ID_THOUSAND) ? 0x0006 : 0x0003;  // Thousand Slash: twice the pick-up
      }
      gSonic.groundSpeed = speed;
      gSonic.actionTimer = turn;
      (z->s).d.x = (speed * ((SONIC_GLIDE_TURN / 2) - turn)) / (SONIC_GLIDE_TURN / 2);
      if ((z->s).d.y < SONIC_GLIDE_FALL) {
        (z->s).d.y += 0x0018;
      } else {
        (z->s).d.y -= 0x0018;
      }
      goto apply_air_motion;
    }
  }

  // Knuckles: climbing. Up/Down move, A jumps off, climbing past the top hops onto it.
  if (gSonic.state == SM_CLIMB) {
    s32 wx = (z->s).coord.x + (gSonic.facingLeft ? -PIXEL(12) : PIXEL(12));
    bool8 wall = ((GetGroundMetatileAttr(wx, (z->s).coord.y - PIXEL(10)) & 0x0F) == 1) ||
                 ((GetGroundMetatileAttr(wx, (z->s).coord.y - PIXEL(22)) & 0x0F) == 1);
    if (jumpPressed) {
      gSonic.facingLeft = !gSonic.facingLeft;
      (z->s).d.x = gSonic.facingLeft ? -0x0300 : 0x0300;
      (z->s).d.y = -0x02A0;  // SA1: -2.625 up, 3.0 away from the wall
      gSonic.state = SM_JUMP;
      gSonic.jumpHeld = TRUE;
      gSonic.airActionUsed = FALSE;
      Sonic_PlaySfx(SONIC_SFX_JUMP);
    } else if (!wall) {
      (z->s).d.x = gSonic.facingLeft ? -0x0180 : 0x0180;
      (z->s).d.y = -0x0300;
      gSonic.state = SM_FALL;
    } else {
      s32 climb = Sonic_HasEx(z, EXSKILL_ID_THOUSAND) ? (SONIC_CLIMB_SPEED * 2) : SONIC_CLIMB_SPEED;  // Thousand Slash
      (z->s).d.x = gSonic.facingLeft ? -0x0020 : 0x0020;  // stay pressed against the wall
      (z->s).d.y = (held & DPAD_UP) ? -climb : ((held & DPAD_DOWN) ? climb : 0);
    }
    goto apply_air_motion;
  }

  // Variable Jump Height Cut
  if (gSonic.jumpHeld && !jumpHeld) {
    gSonic.jumpHeld = FALSE;
    if ((z->s).d.y < jumpCut) {
      (z->s).d.y = jumpCut;
    }
  }

  // Mid-air Actions
  if ((gSonic.state == SM_JUMP) || (gSonic.state == SM_FALL)) {
    if (jumpPressed && ((gSonic.character == CHAR_TAILS) || (gSonic.character == CHAR_KNUCKLES)) && Sonic_CanAirAction(z)) {
      Sonic_ConsumeAirAction(z);
      gSonic.homingTarget = NULL;
      if (gSonic.character == CHAR_TAILS) {
        gSonic.state = SM_FLY;
        gSonic.actionTimer = SONIC_FLY_TIME;
        gSonic.comboStep = 2;
        Sonic_PlaySfx(SONIC_SFX_TAIL_SWIPE);
      } else {
        // Knuckles (SA1 Player_Knuckles_InitGlide)
        // Thunder: a faster glide
        s32 start = Sonic_HasBody(z, BODY_CHIP_THUNDER) ? (SONIC_GLIDE_START * 3) / 2 : SONIC_GLIDE_START;
        gSonic.state = SM_GLIDE;
        gSonic.groundSpeed = start;
        gSonic.actionTimer = gSonic.facingLeft ? SONIC_GLIDE_TURN : 0;
        (z->s).d.x = gSonic.facingLeft ? -start : start;
        (z->s).d.y += 0x0180;
        if ((z->s).d.y < 0) (z->s).d.y = 0;
        Sonic_PlaySfx(SONIC_SFX_SPIN);
      }
      goto apply_air_motion;
    } else if (jumpPressed) {
      // Check Wall Kick first if right next to a wall!
      {
        bool8 wallOnRight = ((GetGroundMetatileAttr((z->s).coord.x + PIXEL(12), (z->s).coord.y - PIXEL(10)) & 0x0F) == 1) ||
                            ((GetGroundMetatileAttr((z->s).coord.x + PIXEL(12), (z->s).coord.y - PIXEL(22)) & 0x0F) == 1);
        bool8 wallOnLeft  = ((GetGroundMetatileAttr((z->s).coord.x - PIXEL(12), (z->s).coord.y - PIXEL(10)) & 0x0F) == 1) ||
                            ((GetGroundMetatileAttr((z->s).coord.x - PIXEL(12), (z->s).coord.y - PIXEL(22)) & 0x0F) == 1);
        if (wallOnRight || wallOnLeft) {
          gSonic.facingLeft = wallOnRight;
          (z->s).d.x = wallOnRight ? -0x0380 : 0x0380;
          (z->s).d.y = SONIC_JUMP_FORCE;
          gSonic.state = SM_JUMP;
          gSonic.jumpHeld = TRUE;
          gSonic.airActionUsed = FALSE;
          Sonic_PlaySfx(SONIC_SFX_JUMP);
          goto apply_air_motion;
        }
      }

      if ((gSonic.character == CHAR_SONIC) && Sonic_CanAirAction(z)) {
        struct Entity* target = findHomingTarget(z);
        Sonic_ConsumeAirAction(z);
        if (target != NULL) {
          gSonic.state = SM_HOMING;
          gSonic.homingTarget = target;
          gSonic.actionTimer = SONIC_HOMING_MAX_TIME;
          Sonic_PlaySfx(SONIC_SFX_SPINDASH);
        } else if (Sonic_HasBody(z, BODY_CHIP_THUNDER)) {
          // Thunder Jump: a second jump with an insta-shield hitbox around it
          gSonic.state = SM_INSTASHIELD;
          gSonic.actionTimer = SONIC_INSTASHIELD_TIME;
          gSonic.jumpHeld = TRUE;
          (z->s).d.y = (SONIC_JUMP_FORCE * 7) >> 3;
          Sonic_PlaySfx(SONIC_SFX_JUMP);
        } else {
          gSonic.state = SM_INSTASHIELD;
          gSonic.actionTimer = SONIC_INSTASHIELD_TIME;
          Sonic_PlaySfx(SONIC_SFX_SPIN);
        }
      }
    } else if (airDashPressed && ((held & DPAD_DOWN) != 0) && Sonic_HasBody(z, BODY_CHIP_ICE) && Sonic_CanAirAction(z)) {
      // Ice Stomp
      Sonic_ConsumeAirAction(z);
      gSonic.state = SM_STOMP;
      gSonic.homingTarget = NULL;
      Sonic_PlaySfx(SONIC_SFX_SPINDASH);
      goto apply_air_motion;
    } else if (airDashPressed && (gSonic.character == CHAR_AMY) && Sonic_CanAirAction(z)) {
      // Amy (SA1 Player_Amy_804948C): B spins the hammer, Down+B swirls it in place
      Sonic_ConsumeAirAction(z);
      gSonic.homingTarget = NULL;
      if ((held & DPAD_DOWN) != 0) {
        gSonic.state = SM_SWIRL;
        (z->s).d.x = 0;
      } else {
        gSonic.state = SM_INSTASHIELD;
      }
      gSonic.actionTimer = SONIC_HAMMER_TIME;
      Sonic_PlaySfx(SONIC_SFX_TAIL_SWIPE);
      goto apply_air_motion;
    } else if (airDashPressed && Sonic_CanAirAction(z) &&
               ((gSonic.character == CHAR_SONIC) || ((gSonic.character == CHAR_TAILS) && Sonic_HasBody(z, BODY_CHIP_FLAME)))) {
      bool8 fire = Sonic_HasBody(z, BODY_CHIP_FLAME);
      s32 boost = (SONIC_MAX_SPEED >> 2);
      s32 minSpeed = fire ? 0x0600 : 0x0400;  // Fire Boost: faster and longer
      if (left) gSonic.facingLeft = TRUE;
      else if (right) gSonic.facingLeft = FALSE;
      if (gSonic.facingLeft) {
        (z->s).d.x -= boost;
        if ((z->s).d.x > -minSpeed) (z->s).d.x = -minSpeed;
      } else {
        (z->s).d.x += boost;
        if ((z->s).d.x < minSpeed) (z->s).d.x = minSpeed;
      }
      (z->s).d.y = 0;
      gSonic.state = SM_AIRDASH;
      gSonic.actionTimer = fire ? (SONIC_AIRDASH_TIME * 3 / 2) : SONIC_AIRDASH_TIME;
      Sonic_ConsumeAirAction(z);
      Sonic_PlaySfx(SONIC_SFX_TAIL_SWIPE);
    }
  }

  // Sundering Fist (SMASH): Drop Dash. Release A after the jump, then hold it
  // again; landing with a full charge launches a roll.
  if (Sonic_HasEx(z, EXSKILL_ID_SMASH) && !gSonic.jumpHeld && jumpHeld &&
      ((gSonic.state == SM_JUMP) || (gSonic.state == SM_INSTASHIELD))) {
    if (gSonic.dropDash < 255) {
      gSonic.dropDash++;
    }
  } else if (!jumpHeld) {
    gSonic.dropDash = 0;
  }

  // SA1 Air Horizontal Acceleration
  if (left && !right) {
    gSonic.facingLeft = TRUE;
    if ((z->s).d.x > -maxAirX) {
      (z->s).d.x -= airAccel;
      if ((z->s).d.x < -maxAirX) (z->s).d.x = -maxAirX;
    }
  } else if (right && !left) {
    gSonic.facingLeft = FALSE;
    if ((z->s).d.x < maxAirX) {
      (z->s).d.x += airAccel;
      if ((z->s).d.x > maxAirX) (z->s).d.x = maxAirX;
    }
  }

  // Ladder drop ends once Down is released and Sonic is past the rung he left
  if (gSonic.ladderDrop && ((held & DPAD_DOWN) == 0) && ((z->s).coord.y >= gSonic.ladderDropY + PIXEL(16))) {
    gSonic.ladderDrop = FALSE;
  }

  // Gravity
  (z->s).d.y += grav;
  if ((z->s).d.y > SONIC_AIR_SPEED_MAX) {
    (z->s).d.y = SONIC_AIR_SPEED_MAX;
  }

apply_air_motion:
  range = ((gSonic.state == SM_FALL) || (gSonic.state == SM_FLY) || (gSonic.state == SM_GLIDE) || (gSonic.state == SM_CLIMB))
              ? &sSonicStandRange
              : &sSonicCurlRange;

  // Sub-stepped front + back wall collision!
  wallAttr = sonicMoveX(z, (z->s).d.x, range);
  if (wallAttr != 0) {
    (z->s).d.x = 0;
    if (gSonic.state == SM_GLIDE) {
      gSonic.state = SM_CLIMB;
      (z->s).d.y = 0;
    }
    if (gSonic.state == SM_HOMING) {
      gSonic.state = SM_JUMP;
      gSonic.homingTarget = NULL;
      gSonic.homingGrace = SONIC_HOMING_GRACE;
    }
  }

  // Sub-stepped ceiling / floor collision!
  yHit = sonicMoveY(z, (z->s).d.y, range);
  if (yHit != 0) {
    if ((z->s).d.y < 0) {
      (z->s).d.y = 0;
    } else {
      gSonic.groundSpeed = (gSonic.state == SM_STOMP) ? 0 : (z->s).d.x;
      (z->s).d.y = 0;
      if (gSonic.dropDash >= SONIC_DROPDASH_CHARGE) {
        s32 dir = gSonic.facingLeft ? -1 : 1;
        if ((held & DPAD_LEFT) != 0) dir = -1, gSonic.facingLeft = TRUE;
        if ((held & DPAD_RIGHT) != 0) dir = 1, gSonic.facingLeft = FALSE;
        gSonic.groundSpeed = dir * SONIC_DROPDASH_SPEED;
        gSonic.dropDash = 0;
        gSonic.ladderDrop = FALSE;
        gSonic.airActionUsed = FALSE;
        gSonic.homingTarget = NULL;
        gSonic.enemyChain = 0;
        (z->s).mode[1] = ZERO_GROUND;
        (z->s).mode[2] = 0;
        z->isGround = TRUE;
        gSonic.state = SM_ROLL;
        if (gSonic.character == CHAR_AMY) {
          gSonic.state = SM_GROUND_SLIDE;  // she cannot roll: an attacking skid instead
          gSonic.comboStep = 1;
        }
        Sonic_PlaySfx(SONIC_SFX_SPINDASH);
        return;
      }
      gSonic.dropDash = 0;
      gSonic.ladderDrop = FALSE;
      gSonic.airActionUsed = FALSE;
      gSonic.homingTarget = NULL;
      gSonic.enemyChain = 0;
      (z->s).mode[1] = ZERO_GROUND;
      (z->s).mode[2] = 0;
      z->isGround = TRUE;

      if ((gSonic.state == SM_GLIDE) && jumpHeld) {
        gSonic.state = SM_GROUND_SLIDE;  // Knuckles keeps sliding while A is held
        gSonic.comboStep = 0;
        return;
      }
      if ((gSonic.state == SM_LEAP) && (gSonic.comboStep == 1)) {
        s32 speed = (gSonic.groundSpeed < 0) ? -gSonic.groundSpeed : gSonic.groundSpeed;
        if (speed < 0x0200) speed = 0x0200;
        gSonic.groundSpeed = gSonic.facingLeft ? -speed : speed;
        gSonic.state = SM_GROUND_SLIDE;
        return;
      }
      gSonic.comboStep = 0;
      if ((gSonic.groundSpeed >= SONIC_RUN_ANIM_SPEED) || (gSonic.groundSpeed <= -SONIC_RUN_ANIM_SPEED)) {
        gSonic.state = SM_RUN;
      } else if (gSonic.groundSpeed != 0) {
        gSonic.state = SM_WALK;
      } else {
        gSonic.state = SM_IDLE;
      }
    }
  }
  (void)floorAttr;
}

// ============================================================================
// Select Sprite Animation from Current State
// ============================================================================
static void syncSonicAnimation(struct Zero* z) {
  u8 mode = (z->s).mode[1];
  s32 dx = (z->unk_b4).deltaX;

  // Scripted movement in vanilla-owned modes (walking through boss doors and
  // screen transitions, running to a teleporter): walk in the moving direction.
  if ((mode == ZERO_DOOR_2D) || (mode == ZERO_TELEPORT) || (mode == ZERO_TALK)) {
    if (dx != 0) {
      gSonic.facingLeft = (dx < 0);
      Sonic_SetAnim(z, SONIC_ANIM_WALK);
      return;
    }
  }
  if (mode == ZERO_DOOR_3D) {
    Sonic_SetAnim(z, SONIC_ANIM_DOOR);  // seen from behind, stepping into the background
    return;
  }
  if ((mode == ZERO_TELEPORT) || (mode == ZERO_CYBER)) {
    Sonic_SetAnim(z, SONIC_ANIM_SPIN);  // curls up while beaming in / out
    return;
  }
  if ((mode == ZERO_DOOR_2D) || (mode == ZERO_TALK)) {
    Sonic_SetAnim(z, SONIC_ANIM_IDLE);
    return;
  }
  if (mode == ZERO_BINDED) {
    Sonic_SetAnim(z, SONIC_ANIM_HURT);
    return;
  }
  if (mode == ZERO_LADDER) {
    Sonic_SetAnim(z, SONIC_ANIM_WALL);
    return;
  }

  switch (gSonic.state) {
    case SM_IDLE:
      // Look up while Up is held (scripted input never looks up)
      Sonic_SetAnim(z, (((z->input.raw & INPUT_DISABLED) == 0) && ((gJoypad[0].input & DPAD_UP) != 0)) ? SONIC_ANIM_LOOKUP
                                                                                                       : SONIC_ANIM_IDLE);
      break;
    case SM_WALK:        Sonic_SetAnim(z, SONIC_ANIM_WALK); break;
    case SM_RUN:         Sonic_SetAnim(z, SONIC_ANIM_RUN); break;
    case SM_BRAKE:       Sonic_SetAnim(z, SONIC_ANIM_BRAKE); break;
    case SM_CROUCH:      Sonic_SetAnim(z, SONIC_ANIM_CROUCH); break;
    // Amy has no roll: she crouches to charge and leaps (her SPINDASH slot) instead
    case SM_SPINDASH:    Sonic_SetAnim(z, (gSonic.character == CHAR_AMY) ? SONIC_ANIM_CROUCH : SONIC_ANIM_SPINDASH); break;
    case SM_ROLL:
      if (gSonic.character == CHAR_AMY) {
        Sonic_SetAnim(z, SONIC_ANIM_SPINDASH);
        break;
      }
    case SM_JUMP:
    case SM_HOMING:
    case SM_STOMP:       Sonic_SetAnim(z, SONIC_ANIM_SPIN); break;
    case SM_INSTASHIELD: Sonic_SetAnim(z, (gSonic.character == CHAR_AMY) ? SONIC_ANIM_SPECIAL_A : SONIC_ANIM_SPIN); break;
    case SM_FLY:         Sonic_SetAnim(z, (gSonic.actionTimer > 0) ? SONIC_ANIM_SPECIAL_A : SONIC_ANIM_SPECIAL_B); break;
    case SM_SWIRL:       Sonic_SetAnim(z, SONIC_ANIM_SPECIAL_B); break;
    case SM_GROUND_SLIDE: Sonic_SetAnim(z, (gSonic.character == CHAR_AMY) ? SONIC_ANIM_SPECIAL_D : SONIC_ANIM_SPECIAL_C); break;
    case SM_HAMMER_JUMP: Sonic_SetAnim(z, SONIC_ANIM_SPECIAL_C); break;
    case SM_UPPERCUT:    Sonic_SetAnim(z, SONIC_ANIM_SPECIAL_D); break;
    case SM_LEAP:        Sonic_SetAnim(z, (gSonic.comboStep == 1) ? SONIC_ANIM_SPECIAL_D : SONIC_ANIM_SPINDASH); break;
    case SM_GLIDE:       Sonic_SetAnim(z, SONIC_ANIM_SPECIAL_A); break;
    case SM_CLIMB:       Sonic_SetAnim(z, ((z->s).d.y == 0) ? SONIC_ANIM_SPECIAL_E : SONIC_ANIM_SPECIAL_B); break;
    case SM_FALL:        Sonic_SetAnim(z, SONIC_ANIM_FALL); break;
    case SM_SOMERSAULT:  Sonic_SetAnim(z, SONIC_ANIM_SOMERSAULT); break;
    case SM_SLIDE:       Sonic_SetAnim(z, SONIC_ANIM_SLIDE); break;
    case SM_AIRDASH:     Sonic_SetAnim(z, SONIC_ANIM_AIRDASH); break;
    case SM_HURT:        Sonic_SetAnim(z, SONIC_ANIM_HURT); break;
    case SM_DEAD:        Sonic_SetAnim(z, SONIC_ANIM_DEAD); break;
    case SM_WALL_SLIDE:  Sonic_SetAnim(z, SONIC_ANIM_WALL); break;
    default:             Sonic_SetAnim(z, SONIC_ANIM_IDLE); break;
  }
}

// ============================================================================
// Main Per-Frame Update
// ============================================================================
void Sonic_Update(struct Zero* z) {
  u16 held = 0;
  u16 pressed = 0;
  u8 mode = (z->s).mode[1];

  if (gSonic.invulnTimer > 0) {
    gSonic.invulnTimer--;
  }
  if (gSonic.hitBounceTimer > 0) {
    gSonic.hitBounceTimer--;
  }
  if (gSonic.homingGrace > 0) {
    gSonic.homingGrace--;
  }

  if ((mode == ZERO_GROUND || mode == ZERO_AIR || mode == ZERO_WALL || mode == ZERO_LADDER) &&
      (gSonic.state != SM_DEAD)) {
    gSonic.stageTimerFrames++;
  }

  // Update scattered/dropped Rings and stage Ring Boxes!
  Sonic_UpdateScatteredRings(z);
  Sonic_UpdateRingBoxes(z);
  Sonic_UpdateAura(z);
  Sonic_UpdateChips(z);

  if ((mode != ZERO_GROUND) && (mode != ZERO_AIR) && (mode != ZERO_WALL)) {
    // Vanilla mode handlers (teleport, doors, talk, ladder, bind, cyber door) wait on
    // Zero's motion timing (ANIM_NEXT_GOTO / ANIM_END). Step it without drawing Zero.
    if ((z->s).motion.table != NULL) {
      StepAnimState(&(z->s).motion);
    }
    if (mode == ZERO_DAMAGED) {
      gSonic.state = SM_DEAD;
    } else if ((mode == ZERO_DOOR_2D) || (mode == ZERO_DOOR_3D)) {
      SetDDP(&z->body, &gZeroCollisions[POSTURE_DOOR_2D]);
    }
    syncSonicAnimation(z);
    Sonic_UpdateAnim(z);
    return;
  }

  // 2D Boss Door / Area Transition Trigger!
  // (Door's onCollision sets z->isAreaChange = TRUE; vanilla Zero checks this in HandlePlayerInput)
  if (z->isAreaChange) {
    (z->s).mode[1] = ZERO_DOOR_2D;
    (z->s).mode[2] = 0;
    (z->s).mode[3] = 0;
    gSonic.groundSpeed = 0;
    (z->s).d.x = 0;
    (z->s).d.y = 0;
    SetDDP(&z->body, &gZeroCollisions[POSTURE_DOOR_2D]);
    syncSonicAnimation(z);
    Sonic_UpdateAnim(z);
    return;
  }

  // Read GBA joypad, or follow MMZ3 scripted forcekeyinput (e.g. walkto)
  if ((z->input.raw & INPUT_DISABLED) == 0) {
    held = gJoypad[0].input & 0x03FF;
    pressed = gJoypad[0].pressed & 0x03FF;
  } else if (z->input.raw != 0xFFFF) {
    held = z->input.raw & (DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN);
    pressed = 0;
  }

  // 3D door / NPC talk interaction on Up
  if ((mode == ZERO_GROUND) && ((pressed & DPAD_UP) != 0)) {
    if (gCollisionManager.door != NULL) {
      (z->s).mode[1] = ZERO_DOOR_3D;
      (z->s).mode[2] = 0;
      gSonic.groundSpeed = 0;
      SetDDP(&z->body, &gZeroCollisions[POSTURE_DOOR_3D]);
      syncSonicAnimation(z);
      Sonic_UpdateAnim(z);
      return;
    }
    if (gCollisionManager.talkTo != NULL) {
      struct Entity* npc = gCollisionManager.talkTo->parent;
      if (npc != NULL) {
        gSonic.facingLeft = ((npc->coord).x < (z->s).coord.x);
      }
      (z->s).mode[1] = ZERO_TALK;
      (z->s).mode[2] = 0;
      gSonic.groundSpeed = 0;
      syncSonicAnimation(z);
      Sonic_UpdateAnim(z);
      return;
    }
  }

  if (mode == ZERO_GROUND) {
    updateGround(z, held, pressed);
  } else {
    updateAir(z, held, pressed);
  }

  Sonic_ApplyAttackHitbox(z);
  syncSonicAnimation(z);
  Sonic_UpdateAnim(z);
}

// ============================================================================
// Combat & Damage Collision Callback
// ============================================================================
void Sonic_OnCollision(struct Zero* z, struct Body* body) {
  struct Entity* other = NULL;
  bool8 hitFromRight = FALSE;

  if (body->enemy != NULL) {
    other = (struct Entity*)body->enemy->parent;
    if (other != NULL) {
      hitFromRight = (other->coord.x > (z->s).coord.x) ? TRUE : FALSE;
    }
  }

  // Case 1: Sonic's attack DDP hitbox hit an enemy or boss!
  if ((body->processing != NULL) && (body->processing->kind == DDP)) {
    if (Sonic_IsAttacking()) {
      u8 chainIdx = gSonic.enemyChain;
      if (chainIdx > 3) chainIdx = 3;
      Sonic_AddScore(sEnemyChainPoints[chainIdx]);
      if (gSonic.enemyChain < 3) {
        gSonic.enemyChain++;
      }

      // Rings for a kill come from the enemy's own death drop (TryDropItem)
      if (Sonic_HasEx(z, EXSKILL_ID_SOUL) && (gSonic.hitBounceTimer == 0)) {
        Sonic_AddRings(z, 1);  // Soul Launcher: a ring per hit
      }

      // Bounce upward if airborne!
      if ((z->s).mode[1] == ZERO_AIR) {
        (z->s).d.y = SONIC_BOUNCE_VY;
        if (gSonic.state == SM_HOMING) {
          (z->s).d.x = hitFromRight ? -0x0180 : 0x0180;
          gSonic.state = SM_JUMP;
          gSonic.homingTarget = NULL;
          gSonic.homingGrace = SONIC_HOMING_GRACE;
        }
        gSonic.airActionUsed = FALSE;
      }
      gSonic.hitBounceTimer = 14;
      (z->body).invincibleTime = 14;
      PlaySound(SE_ZAKO_STUN);
      return;
    }
  }

  // Case 2: Contact/projectile damage on Sonic's DRP from an enemy or hazard
  if ((body->hitboxFlags & (BODY_STATUS_WHITE | BODY_STATUS_DEAD)) != 0) {
    bool8 shielded = (Sonic_HasFoot(z, FOOT_CHIP_SHADOW) && Sonic_IsAttacking()) ||
                     ((gSonic.state == SM_AIRDASH) && Sonic_HasBody(z, BODY_CHIP_FLAME)) ||
                     (gSonic.state == SM_STOMP);
    if (!shielded && (gSonic.hitBounceTimer == 0) && (gSonic.homingGrace == 0) && (gSonic.state != SM_INSTASHIELD) && (gSonic.state != SM_HOMING)) {
      Sonic_TriggerHurt(z, hitFromRight);
    }
  }
  // Rings are Sonic's health: the collision system already took HP, so give it back
  // unless he really died (HP 0 makes vanilla code kill him at the next door/teleport).
  if (gSonic.state != SM_DEAD) {
    (z->body).hp = GetMaxHP(z);
  }
}
