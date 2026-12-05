#include "sonic.h"

#include "animation.h"
#include "collision.h"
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
extern const AnimCmd* const gSonicAnimSeq_FALL[];
extern const AnimCmd* const gSonicAnimSeq_SOMERSAULT[];
extern const AnimCmd* const gSonicAnimSeq_SLIDE[];
extern const AnimCmd* const gSonicAnimSeq_AIRDASH[];
extern const AnimCmd* const gSonicAnimSeq_HURT[];
extern const AnimCmd* const gSonicAnimSeq_DEAD[];
extern const AnimCmd* const gSonicAnimSeq_WALL[];
extern const AnimCmd* const gSonicAnimSeq_DOOR[];

// Tails sprite tables (src/sonic/sonic_sprites.s)
extern const struct Graphic gSonicGraphicHeader_TAILS_IDLE[];
extern const struct Graphic gSonicGraphicHeader_TAILS_WALK[];
extern const struct Graphic gSonicGraphicHeader_TAILS_RUN[];
extern const struct Graphic gSonicGraphicHeader_TAILS_SPIN[];
extern const struct Graphic gSonicGraphicHeader_TAILS_SPINDASH[];
extern const struct Graphic gSonicGraphicHeader_TAILS_BRAKE[];
extern const struct Graphic gSonicGraphicHeader_TAILS_CROUCH[];
extern const struct Graphic gSonicGraphicHeader_TAILS_FALL[];
extern const struct Graphic gSonicGraphicHeader_TAILS_SWIPE[];
extern const struct Graphic gSonicGraphicHeader_TAILS_SLIDE[];
extern const struct Graphic gSonicGraphicHeader_TAILS_FLY[];
extern const struct Graphic gSonicGraphicHeader_TAILS_HURT[];
extern const struct Graphic gSonicGraphicHeader_TAILS_DEAD[];
extern const struct Graphic gSonicGraphicHeader_TAILS_WALL[];
extern const struct Graphic gSonicGraphicHeader_TAILS_DOOR[];

extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_IDLE[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_WALK[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_RUN[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_SPIN[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_SPINDASH[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_BRAKE[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_CROUCH[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_FALL[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_SWIPE[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_SLIDE[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_FLY[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_HURT[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_DEAD[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_WALL[];
extern const struct MetaspriteHeader gSonicMetaSprite_TAILS_DOOR[];

extern const AnimCmd* const gSonicAnimSeq_TAILS_IDLE[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_WALK[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_RUN[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_SPIN[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_SPINDASH[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_BRAKE[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_CROUCH[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_FALL[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_SWIPE[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_SLIDE[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_FLY[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_HURT[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_DEAD[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_WALL[];
extern const AnimCmd* const gSonicAnimSeq_TAILS_DOOR[];

static const struct Graphic* const sCharGraphics[2][15] = {
  [CHAR_SONIC] = {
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
  },
  [CHAR_TAILS] = {
    gSonicGraphicHeader_TAILS_IDLE,
    gSonicGraphicHeader_TAILS_WALK,
    gSonicGraphicHeader_TAILS_RUN,
    gSonicGraphicHeader_TAILS_SPIN,
    gSonicGraphicHeader_TAILS_SPINDASH,
    gSonicGraphicHeader_TAILS_BRAKE,
    gSonicGraphicHeader_TAILS_CROUCH,
    gSonicGraphicHeader_TAILS_FALL,
    gSonicGraphicHeader_TAILS_SWIPE,
    gSonicGraphicHeader_TAILS_SLIDE,
    gSonicGraphicHeader_TAILS_FLY,
    gSonicGraphicHeader_TAILS_HURT,
    gSonicGraphicHeader_TAILS_DEAD,
    gSonicGraphicHeader_TAILS_WALL,
    gSonicGraphicHeader_TAILS_DOOR,
  },
};

static const struct MetaspriteHeader* const sCharMetasprites[2][15] = {
  [CHAR_SONIC] = {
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
  },
  [CHAR_TAILS] = {
    gSonicMetaSprite_TAILS_IDLE,
    gSonicMetaSprite_TAILS_WALK,
    gSonicMetaSprite_TAILS_RUN,
    gSonicMetaSprite_TAILS_SPIN,
    gSonicMetaSprite_TAILS_SPINDASH,
    gSonicMetaSprite_TAILS_BRAKE,
    gSonicMetaSprite_TAILS_CROUCH,
    gSonicMetaSprite_TAILS_FALL,
    gSonicMetaSprite_TAILS_SWIPE,
    gSonicMetaSprite_TAILS_SLIDE,
    gSonicMetaSprite_TAILS_FLY,
    gSonicMetaSprite_TAILS_HURT,
    gSonicMetaSprite_TAILS_DEAD,
    gSonicMetaSprite_TAILS_WALL,
    gSonicMetaSprite_TAILS_DOOR,
  },
};

static const AnimCmd* const* const sCharAnimSeqs[2][15] = {
  [CHAR_SONIC] = {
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
  },
  [CHAR_TAILS] = {
    gSonicAnimSeq_TAILS_IDLE,
    gSonicAnimSeq_TAILS_WALK,
    gSonicAnimSeq_TAILS_RUN,
    gSonicAnimSeq_TAILS_SPIN,
    gSonicAnimSeq_TAILS_SPINDASH,
    gSonicAnimSeq_TAILS_BRAKE,
    gSonicAnimSeq_TAILS_CROUCH,
    gSonicAnimSeq_TAILS_FALL,
    gSonicAnimSeq_TAILS_SWIPE,
    gSonicAnimSeq_TAILS_SLIDE,
    gSonicAnimSeq_TAILS_FLY,
    gSonicAnimSeq_TAILS_HURT,
    gSonicAnimSeq_TAILS_DEAD,
    gSonicAnimSeq_TAILS_WALL,
    gSonicAnimSeq_TAILS_DOOR,
  },
};

// Exact SA1 Spin Dash launch speeds (from SAT-R/sa2 sSpinDashSpeeds[9])
static const s16 sSpinDashSpeeds[9] = {
  0x0600, 0x0660, 0x06C0, 0x0720, 0x0780, 0x07E0, 0x0840, 0x08A0, 0x0900,
};

// Sonic chain score table (100 -> 200 -> 500 -> 1000)
static const u16 sEnemyChainPoints[4] = { 100, 200, 500, 1000 };

// Terrain bounding boxes aligned with MMZ3's gZeroRanges[POSTURE_IDLE]
static const struct Rect sSonicStandRange = { 0, -PIXEL(15), PIXEL(16), PIXEL(30) };
static const struct Rect sSonicCurlRange  = { 0, -PIXEL(11), PIXEL(16), PIXEL(22) };

// Native MMZ3 collision templates:
static const struct Collision sSonicNormalCollision[1] = {
  {
    kind : DRP,
    faction : FACTION_ALLY,
    special : 0,
    damage : 0,
    LAYER(0xFFFFFFFF),
    hitzone : 1,
    hardness : 0,
    unk_0a : 0,
    remaining : 0,
    layer : 0x00000001,
    range : { 0, -PIXEL(14), PIXEL(14), PIXEL(24) },
  },
};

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
    special : 0,
    damage : 0,
    LAYER(0xFFFFFFFF),
    hitzone : 1,
    hardness : 0,
    unk_0a : 0,
    remaining : 0,
    layer : 0x00000001,
    range : { 0, -PIXEL(10), PIXEL(10), PIXEL(16) },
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
// Character Switching (Sonic <-> Tails)
// ============================================================================
void Sonic_SetCharacter(struct Zero* z, u8 charId) {
  if (charId > CHAR_TAILS) {
    charId = CHAR_SONIC;
  }
  gSonic.character = charId;
  gSonic.animId = 0xFF;
  gSonic.animTexture = 0xFF;
  gSonic.flyTimer = 0;
  gSonic.homingTarget = NULL;
  if (gSonic.state == SM_FLY) {
    gSonic.state = SM_FALL;
  }
  if (z != NULL) {
    LoadZeroPalette(&z->s, 0);
  }
}

// ============================================================================
// Dynamic Sprite Animation Driver (Sonic or Tails)
// ============================================================================
void Sonic_SetAnim(struct Zero* z, u8 animId) {
  u8 ch = (gSonic.character <= CHAR_TAILS) ? gSonic.character : CHAR_SONIC;
  if (animId >= 15) {
    animId = SONIC_ANIM_IDLE;
  }
  if (gSonic.animId == animId) {
    return;
  }
  gSonic.animId = animId;
  gSonic.animTexture = 0xFF;
  ResetAnimState(&(z->s).motion, sCharAnimSeqs[ch][animId]);
  (z->s).spr.sprites = (struct MetaspriteHeader*)sCharMetasprites[ch][animId];
  SetAnimSubID(&(z->s).motion, 0);
}

void Sonic_UpdateAnim(struct Zero* z) {
  u8 ch = (gSonic.character <= CHAR_TAILS) ? gSonic.character : CHAR_SONIC;
  u8 animId = gSonic.animId;
  u8 spriteIdx;
  u8 texture;
  struct Sprite* spr = &(z->s).spr;
  const struct MetaspriteHeader* meta;

  if (animId >= 15) {
    animId = SONIC_ANIM_IDLE;
    gSonic.animId = animId;
  }

  StepAnimState(&(z->s).motion);
  spriteIdx = (z->s).motion.table[(z->s).motion.id][(z->s).motion.cmdIdx].param;
  spr->spriteIdx = spriteIdx;

  meta = sCharMetasprites[ch][animId];
  spr->sprites = (struct MetaspriteHeader*)meta;

  texture = meta[spriteIdx].texture;
  if (texture != gSonic.animTexture) {
    gSonic.animTexture = texture;
    RequestGraphicTransfer((void*)&sCharGraphics[ch][animId][texture], (void*)(((z->s).tileNum) * 32 + 0x10000));
  }

  spr->oam.tileNum = (z->s).tileNum;
  spr->oam.paletteNum = (z->s).palID;

  // Apply facing flip (SA1 raw PNG tiles face left, so xflip=TRUE faces right)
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
      return TRUE;
    default:
      return FALSE;
  }
}

void Sonic_ApplyAttackHitbox(struct Zero* z) {
  if (gSonic.state == SM_INSTASHIELD) {
    SetDDP(&z->body, sSonicInstaShieldCollision);
  } else if (Sonic_IsAttacking()) {
    SetDDP(&z->body, sSonicSpinCollision);
  } else {
    SetDDP(&z->body, sSonicNormalCollision);
  }
}

// ============================================================================
// Rock-Solid Sub-Stepped Terrain Collision (Front + Back Wall Pushout!)
// ============================================================================
static metatile_attr_t pushoutBothWalls(struct Zero* z, const struct Rect* range) {
  metatile_attr_t a1 = PushoutWallX(z, range, FALSE);  // Front wall!
  metatile_attr_t a2 = PushoutWallX(z, range, TRUE);   // Back wall!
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
      hit = PushoutByCeiling(z, range, TRUE);
      if (hit != 0) {
        break;
      }
    } else {
      hit = PushoutByFloor1(z, range, TRUE);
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

  for (hb = gCollisionManager.list[FACTION_ENEMY][DRP]; hb != NULL; hb = hb->next) {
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
    if ((dx > SONIC_HOMING_RANGE) || (dx < -SONIC_HOMING_RANGE)) {
      continue;
    }
    if ((dy > SONIC_HOMING_RANGE) || (dy < -SONIC_HOMING_RANGE)) {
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
  gSonic.flyTimer = 0;
  gSonic.flySfxTimer = 0;

  if (!gSonic.initialized) {
    gSonic.initialized = TRUE;
    gSonic.character = CHAR_SONIC;
    gSonic.score = 0;
    Sonic_ResetStageState();
  } else if (wasDead || (gSonic.rings < SONIC_START_RINGS)) {
    // Always spawn with at least 10 Rings!
    gSonic.rings = SONIC_START_RINGS;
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
  gSonic.flyTimer = 0;
  (z->s).d.x = gSonic.groundSpeed;
  (z->s).d.y = uw ? SONIC_JUMP_FORCE_UW : SONIC_JUMP_FORCE;
  (z->s).mode[1] = ZERO_AIR;
  (z->s).mode[2] = 0;
  Sonic_PlaySfx(SONIC_SFX_JUMP);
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

  gSonic.enemyChain = 0;
  gSonic.airActionUsed = FALSE;
  gSonic.homingTarget = NULL;
  gSonic.flyTimer = 0;

  // 1. Spin Dash Charging State
  if (gSonic.state == SM_SPINDASH) {
    if (!down) {
      u8 idx = gSonic.spindashRev;
      s32 launch;
      if (idx > 8) idx = 8;
      launch = sSpinDashSpeeds[idx];
      gSonic.groundSpeed = gSonic.facingLeft ? -launch : launch;
      gSonic.state = SM_ROLL;
      gSonic.spindashRev = 0;
      Sonic_PlaySfx(SONIC_SFX_SPINDASH);
    } else {
      if (jumpPressed || atkPressed) {
        if (gSonic.spindashRev < 8) {
          gSonic.spindashRev += 2;
          if (gSonic.spindashRev > 8) gSonic.spindashRev = 8;
        }
        Sonic_PlaySfx(SONIC_SFX_SPINDASH_REV);
      }
      gSonic.groundSpeed = 0;
    }
    goto apply_ground_motion;
  }

  // 2. SA1 Ground Attack Combo (Sonic: Somersault -> Slide; Tails: Tail Swipe)
  if ((gSonic.state == SM_SOMERSAULT) || (gSonic.state == SM_SLIDE)) {
    s32 stepDecel = (gSonic.state == SM_SLIDE) ? 0x0020 : 0x0008;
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
    if ((gSonic.character == CHAR_SONIC) && (gSonic.state == SM_SOMERSAULT) && atkPressed && (gSonic.comboStep < 2)) {
      gSonic.state = SM_SLIDE;
      gSonic.comboStep = 2;
      gSonic.actionTimer = SONIC_SLIDE_TIME;
      gSonic.groundSpeed = gSonic.facingLeft ? -0x0380 : 0x0380;
      Sonic_PlaySfx(SONIC_SFX_SPIN);
      goto apply_ground_motion;
    }
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
    }
    if ((gSonic.actionTimer == 0) || (gSonic.groundSpeed == 0)) {
      gSonic.state = SM_IDLE;
      gSonic.comboStep = 0;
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
    if (jumpPressed) {
      gSonic.state = SM_SPINDASH;
      gSonic.spindashRev = 2;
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
  if (jumpPressed) {
    startJump(z);
    return;
  }

  if (atkPressed) {
    gSonic.state = SM_SOMERSAULT;
    gSonic.comboStep = 1;
    gSonic.actionTimer = SONIC_SOMERSAULT_TIME;
    gSonic.groundSpeed = gSonic.facingLeft ? -0x0300 : 0x0300;
    Sonic_PlaySfx((gSonic.character == CHAR_TAILS) ? SONIC_SFX_TAIL_SWIPE : SONIC_SFX_SPIN);
    goto apply_ground_motion;
  }

  if (down) {
    if ((gSonic.groundSpeed >= SONIC_ROLL_MIN_SPEED) || (gSonic.groundSpeed <= -SONIC_ROLL_MIN_SPEED)) {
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
  range = ((gSonic.state == SM_ROLL) || (gSonic.state == SM_CROUCH) || (gSonic.state == SM_SPINDASH) || (gSonic.state == SM_SLIDE))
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
  floorAttr = PushoutByFloor1(z, range, TRUE);
  if (floorAttr == 0) {
    (z->s).coord.y -= PIXEL(6);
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
// Air State Update (SA1 Air Physics, Tails Flight, Homing Attack, Wall Kick)
// ============================================================================
static void updateAir(struct Zero* z, u16 held, u16 pressed) {
  const struct Rect* range;
  s32 grav = isUnderwater(z) ? SONIC_GRAVITY_UW : SONIC_GRAVITY;
  s32 airAccel = isUnderwater(z) ? (SONIC_AIR_ACCEL >> 1) : SONIC_AIR_ACCEL;
  s32 maxAirX = isUnderwater(z) ? 0x0300 : SONIC_MAX_SPEED;
  s32 jumpCut = isUnderwater(z) ? SONIC_JUMP_CUT_UW : SONIC_JUMP_CUT;
  metatile_attr_t floorAttr;
  metatile_attr_t wallAttr;
  metatile_attr_t yHit;
  bool8 left = (held & DPAD_LEFT) != 0;
  bool8 right = (held & DPAD_RIGHT) != 0;
  bool8 jumpPressed = (pressed & A_BUTTON) != 0;
  bool8 jumpHeld = (held & A_BUTTON) != 0;
  bool8 airDashPressed = (pressed & (B_BUTTON | R_BUTTON)) != 0;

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

  // 2. Tails Propeller Flight!
  if (gSonic.state == SM_FLY) {
    if (gSonic.flyTimer > 0) {
      gSonic.flyTimer--;
      if (jumpPressed) {
        (z->s).d.y += TAILS_FLY_LIFT;
        if ((z->s).d.y < TAILS_FLY_MAX_UP) {
          (z->s).d.y = TAILS_FLY_MAX_UP;
        }
      }
      (z->s).d.y += TAILS_FLY_GRAVITY;
      if ((z->s).d.y > TAILS_FLY_MAX_DOWN) {
        (z->s).d.y = TAILS_FLY_MAX_DOWN;
      }
      if (gSonic.flySfxTimer == 0) {
        Sonic_PlaySfx(SONIC_SFX_TAILS_FLY);
        gSonic.flySfxTimer = 18;
      } else {
        gSonic.flySfxTimer--;
      }
    } else {
      // Flight stamina depleted -> gentle fall
      (z->s).d.y += (grav >> 1);
      if ((z->s).d.y > 0x0300) (z->s).d.y = 0x0300;
    }

    // Horizontal flight control
    if (left && !right) {
      gSonic.facingLeft = TRUE;
      if ((z->s).d.x > -0x0280) {
        (z->s).d.x -= airAccel;
        if ((z->s).d.x < -0x0280) (z->s).d.x = -0x0280;
      }
    } else if (right && !left) {
      gSonic.facingLeft = FALSE;
      if ((z->s).d.x < 0x0280) {
        (z->s).d.x += airAccel;
        if ((z->s).d.x > 0x0280) (z->s).d.x = 0x0280;
      }
    } else {
      if ((z->s).d.x > 0) {
        (z->s).d.x -= 0x0008;
        if ((z->s).d.x < 0) (z->s).d.x = 0;
      } else if ((z->s).d.x < 0) {
        (z->s).d.x += 0x0008;
        if ((z->s).d.x > 0) (z->s).d.x = 0;
      }
    }
    goto apply_air_motion;
  }

  // 3. Sonic Homing Attack Rocket!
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
        (z->s).d.x = ((dx >> 8) * SONIC_HOMING_SPEED) / distPx;
        (z->s).d.y = ((dy >> 8) * SONIC_HOMING_SPEED) / distPx;
        gSonic.facingLeft = (dx < 0);
      }
    }
    if (gSonic.actionTimer == 0) {
      gSonic.state = SM_JUMP;
      gSonic.homingTarget = NULL;
      (z->s).d.x = (z->s).d.x >> 1;
      (z->s).d.y = 0;
    }
    goto apply_air_motion;
  }

  // 4. SA1 Air Dash
  if (gSonic.state == SM_AIRDASH) {
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
      (z->s).d.y = 0;
    } else {
      gSonic.state = SM_JUMP;
    }
    goto apply_air_motion;
  }

  // 5. SA1 Insta-Shield timer
  if (gSonic.state == SM_INSTASHIELD) {
    if (gSonic.actionTimer > 0) {
      gSonic.actionTimer--;
    } else {
      gSonic.state = SM_JUMP;
    }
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
    if (jumpPressed) {
      if (gSonic.character == CHAR_TAILS) {
        // TAILS PROPELLER FLIGHT!
        gSonic.state = SM_FLY;
        gSonic.flyTimer = TAILS_FLY_DURATION;
        gSonic.flySfxTimer = 0;
        (z->s).d.y = TAILS_FLY_LIFT;
        Sonic_PlaySfx(SONIC_SFX_TAILS_FLY);
        goto apply_air_motion;
      }

      // Check Wall Kick first if right next to a wall!
      {
        metatile_attr_t wR = GetGroundMetatileAttr((z->s).coord.x + PIXEL(11), (z->s).coord.y - PIXEL(14));
        metatile_attr_t wL = GetGroundMetatileAttr((z->s).coord.x - PIXEL(11), (z->s).coord.y - PIXEL(14));
        if (((wR & 0x0F) == 1) || ((wL & 0x0F) == 1)) {
          bool8 wallOnRight = ((wR & 0x0F) == 1);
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

      if (!gSonic.airActionUsed) {
        struct Entity* target = findHomingTarget(z);
        if (target != NULL) {
          gSonic.state = SM_HOMING;
          gSonic.homingTarget = target;
          gSonic.actionTimer = SONIC_HOMING_MAX_TIME;
          gSonic.airActionUsed = TRUE;
          Sonic_PlaySfx(SONIC_SFX_SPINDASH);
        } else {
          gSonic.state = SM_INSTASHIELD;
          gSonic.actionTimer = SONIC_INSTASHIELD_TIME;
          gSonic.airActionUsed = TRUE;
          Sonic_PlaySfx(SONIC_SFX_SPIN);
        }
      }
    } else if (airDashPressed && !gSonic.airActionUsed) {
      s32 boost = (SONIC_MAX_SPEED >> 2);
      if (left) gSonic.facingLeft = TRUE;
      else if (right) gSonic.facingLeft = FALSE;
      if (gSonic.facingLeft) {
        (z->s).d.x -= boost;
        if ((z->s).d.x > -0x0400) (z->s).d.x = -0x0400;
      } else {
        (z->s).d.x += boost;
        if ((z->s).d.x < 0x0400) (z->s).d.x = 0x0400;
      }
      (z->s).d.y = 0;
      gSonic.state = SM_AIRDASH;
      gSonic.actionTimer = SONIC_AIRDASH_TIME;
      gSonic.airActionUsed = TRUE;
      Sonic_PlaySfx(SONIC_SFX_TAIL_SWIPE);
    }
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

  // Gravity
  (z->s).d.y += grav;
  if ((z->s).d.y > SONIC_AIR_SPEED_MAX) {
    (z->s).d.y = SONIC_AIR_SPEED_MAX;
  }

apply_air_motion:
  range = ((gSonic.state == SM_FALL) || (gSonic.state == SM_FLY)) ? &sSonicStandRange : &sSonicCurlRange;

  // Sub-stepped front + back wall collision!
  wallAttr = sonicMoveX(z, (z->s).d.x, range);
  if (wallAttr != 0) {
    (z->s).d.x = 0;
    if (gSonic.state == SM_HOMING) {
      gSonic.state = SM_JUMP;
      gSonic.homingTarget = NULL;
    }
  }

  // Sub-stepped ceiling / floor collision!
  yHit = sonicMoveY(z, (z->s).d.y, range);
  if (yHit != 0) {
    if ((z->s).d.y < 0) {
      (z->s).d.y = 0;
    } else {
      gSonic.groundSpeed = (z->s).d.x;
      (z->s).d.y = 0;
      gSonic.airActionUsed = FALSE;
      gSonic.homingTarget = NULL;
      gSonic.enemyChain = 0;
      gSonic.flyTimer = 0;
      (z->s).mode[1] = ZERO_GROUND;
      (z->s).mode[2] = 0;
      z->isGround = TRUE;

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

  if ((mode == ZERO_DOOR_2D) || (mode == ZERO_DOOR_3D) || (mode == ZERO_CYBER) || (mode == ZERO_TELEPORT)) {
    Sonic_SetAnim(z, SONIC_ANIM_DOOR);
    return;
  }
  if (mode == ZERO_TALK) {
    Sonic_SetAnim(z, SONIC_ANIM_IDLE);
    return;
  }
  if (mode == ZERO_LADDER) {
    Sonic_SetAnim(z, SONIC_ANIM_WALL);
    return;
  }

  switch (gSonic.state) {
    case SM_IDLE:        Sonic_SetAnim(z, SONIC_ANIM_IDLE); break;
    case SM_WALK:        Sonic_SetAnim(z, SONIC_ANIM_WALK); break;
    case SM_RUN:         Sonic_SetAnim(z, SONIC_ANIM_RUN); break;
    case SM_BRAKE:       Sonic_SetAnim(z, SONIC_ANIM_BRAKE); break;
    case SM_CROUCH:      Sonic_SetAnim(z, SONIC_ANIM_CROUCH); break;
    case SM_SPINDASH:    Sonic_SetAnim(z, SONIC_ANIM_SPINDASH); break;
    case SM_ROLL:
    case SM_JUMP:
    case SM_HOMING:
    case SM_INSTASHIELD: Sonic_SetAnim(z, SONIC_ANIM_SPIN); break;
    case SM_FALL:        Sonic_SetAnim(z, SONIC_ANIM_FALL); break;
    case SM_SOMERSAULT:  Sonic_SetAnim(z, SONIC_ANIM_SOMERSAULT); break;
    case SM_SLIDE:       Sonic_SetAnim(z, SONIC_ANIM_SLIDE); break;
    case SM_AIRDASH:
    case SM_FLY:         Sonic_SetAnim(z, SONIC_ANIM_AIRDASH); break;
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

  if ((mode == ZERO_GROUND || mode == ZERO_AIR || mode == ZERO_WALL || mode == ZERO_LADDER) &&
      (gSonic.state != SM_DEAD)) {
    gSonic.stageTimerFrames++;
  }

  // Update scattered/dropped Rings and stage Ring Boxes!
  Sonic_UpdateScatteredRings(z);
  Sonic_UpdateRingBoxes(z);

  if ((mode != ZERO_GROUND) && (mode != ZERO_AIR) && (mode != ZERO_WALL)) {
    if (mode == ZERO_DAMAGED) {
      gSonic.state = SM_DEAD;
    }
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

  // Quick-swap Sonic <-> Tails anytime with L button!
  if ((pressed & L_BUTTON) != 0) {
    Sonic_SetCharacter(z, (gSonic.character == CHAR_SONIC) ? CHAR_TAILS : CHAR_SONIC);
    Sonic_PlaySfx(SONIC_SFX_RING);
  }

  // 3D door / NPC talk interaction on Up
  if ((mode == ZERO_GROUND) && ((pressed & DPAD_UP) != 0)) {
    if (gCollisionManager.door != NULL) {
      (z->s).mode[1] = ZERO_DOOR_3D;
      (z->s).mode[2] = 0;
      gSonic.groundSpeed = 0;
      syncSonicAnimation(z);
      Sonic_UpdateAnim(z);
      return;
    }
    if (gCollisionManager.talkTo != NULL) {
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

  // Case 1: Attack hitbox hit an enemy or boss!
  if (((body->processing != NULL) && (body->processing->kind == DDP)) || (Sonic_IsAttacking() && ((body->hitboxFlags & BODY_STATUS_WHITE) == 0))) {
    if (Sonic_IsAttacking()) {
      u8 chainIdx = gSonic.enemyChain;
      if (chainIdx > 3) chainIdx = 3;
      Sonic_AddScore(sEnemyChainPoints[chainIdx]);
      if (gSonic.enemyChain < 3) {
        gSonic.enemyChain++;
      }

      // If enemy died from this hit, pop out 2 golden SA1 Rings!
      if ((body->enemy != NULL) && (other != NULL) && ((body->enemy->hp <= 0) || (body->enemy->status & BODY_STATUS_DEAD))) {
        Sonic_SpawnDroppedRings(&other->coord, 2);
      }

      // Bounce upward if airborne!
      if ((z->s).mode[1] == ZERO_AIR) {
        (z->s).d.y = SONIC_BOUNCE_VY;
        if (gSonic.state == SM_HOMING) {
          (z->s).d.x = hitFromRight ? -0x0180 : 0x0180;
          gSonic.state = SM_JUMP;
          gSonic.homingTarget = NULL;
        }
        gSonic.airActionUsed = FALSE;
      }
      gSonic.hitBounceTimer = 14;
      (z->body).invincibleTime = 14;
      PlaySound(SE_ZAKO_STUN);
      return;
    }
  }

  // Case 2: Contact/projectile damage from enemy
  if (body->hitboxFlags & BODY_STATUS_WHITE) {
    if ((gSonic.hitBounceTimer > 0) || (gSonic.state == SM_INSTASHIELD) || (gSonic.state == SM_HOMING)) {
      (z->body).hp = GetMaxHP(z);
      return;
    }
    Sonic_TriggerHurt(z, hitFromRight);
  }
}
