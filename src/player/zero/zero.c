#include "zero.h"

#include "cyberelf.h"
#include "element.h"
#include "global.h"
#include "motion.h"
#include "overworld.h"
#include "physics.h"
#include "player/zero.h"
#include "score.h"
#include "sonic.h"
#include "sound.h"
#include "vfx.h"
#include "weapon.h"
#include "sonic_patch.h"

static const ZeroFunc sHandlePlayerInputs[12];
static const ZeroFunc sZeroUpdates[12];
static const ZeroFunc sZeroAttacks[4];

void onCollision(struct Body* body, Coords32* r1 UNUSED, Coords32* r2 UNUSED);  // vanilla-address trampoline, see sonic_patch.h

void InitPlayerKeyMap(struct Zero* z);
void FUN_08033ed4(struct Zero* z);

// ------------------------------------------------------------------------------------------------------------------------------------

void Zero_Init(struct Zero* z);  // vanilla-address trampoline, see sonic_patch.h
void Zero_Update(struct Zero* z);  // vanilla-address trampoline, see sonic_patch.h

// 0x08028fd8
SONIC_TRAMPOLINE_LOCAL(Zero_Init, SonicPatch_Zero_Init, 744);
SONIC_PATCH void SonicPatch_Zero_Init(struct Zero* z) {
#if 1
  s32 i;
  struct Zero_b4* b4;

  SET_PLAYER_ROUTINE(z, ENTITY_UPDATE);
  InitNonAffineMotion(&z->s);
  ResetDynamicMotion(&z->s);
  (z->s).flags |= DISPLAY;
  (z->s).flags |= FLIPABLE;
  SetSpriteAnimation(z, MOTION(DM000_ZERO_NEUTRAL, 0x00));
  UpdateSpriteAnimation(z);
  if ((z->s).work[1] == 0) {
    (z->s).coord.y = FUN_0800a05c((z->s).coord.x, (z->s).coord.y);
  }
  INIT_BODY(z, gZeroCollisions, 16, onCollision);
  InitPlayerKeyMap(z);
  b4 = &z->unk_b4;
  (z->s).d.x = 0;
  (z->s).d.y = 0;
  (z->s).unk_coord.x = 0;
  (z->s).unk_coord.y = 0;
  (z->s).mode[1] = b4->prevMode = 0;
  (z->s).mode[2] = b4->prevPhase = 0;
  (z->s).mode[3] = 0;
  (z->unk_b4).unused_f0[0] = (z->unk_b4).attackState8[0] = 0;
  (z->unk_b4).unused_f0[1] = (z->unk_b4).attackState8[1] = 0;
  (z->unk_b4).unused_f0[2] = (z->unk_b4).attackState8[2] = 0;
  (z->unk_b4).unused_f0[3] = (z->unk_b4).attackState8[3] = 0;
  (z->unk_b4).sound = MUS_NONE;
  (z->unk_b4).mainCopy = (b4->status).weapons[0];
  (z->unk_b4).subCopy = (b4->status).weapons[1];

  // Unreached?
  if ((b4->status).weapons[0] == (b4->status).weapons[1]) {
    u8 i;
    (b4->status).satelites[0] = ELF_NONE;
    (b4->status).satelites[1] = ELF_NONE;

    for (i = 0; i < 12; i++) {
      u32 n = 1 << i;
      if (((b4->status).unlockedExSkill & n) && ((b4->status).exSkill & n)) {
        (b4->status).exSkill &= ~n;
      }
    }
  }

  (z->unk_b4).shadow = NULL;
  (z->unk_b4).deltaX = 0;
  (z->unk_b4).softPlatform = FALSE;
  (z->unk_b4).softPlatformY = 0;
  z->isAreaChange = FALSE;
  z->airJumpped = 0;
  z->ripple = FALSE;
  z->canSplashJump = FALSE;
  z->slow = 0;
  z->idleFrame = 0;
  z->unk_121 = ELF_NONE;
  z->blown = FALSE;
  FUN_08033ed4(z);

  for (i = 0; i < 16; i++) {
    z->hazardIDs[i] = 0xFFFF;
  }
  z->isGround = FALSE;
  *((u32*)&z->horizontalSlide) = 0;
  z->globbed = FALSE;
  if (FLAG(gCurStory.s.gameflags, IN_CYBERSPACE)) {
    z->inCyberSpace = TRUE;
  } else {
    z->inCyberSpace = FALSE;
  }
  z->elfMotion = 0;
  z->subtankFilledFrame = 0;
  z->unk_234 = 0;
  z->unk_149 = 0;

  if (((b4->status).maxHP == 0) || (GetMaxHP(z) < (b4->status).maxHP)) {
    (b4->status).maxHP = GetMaxHP(z);
  }
  (z->body).hp = (b4->status).maxHP;
  CreateChargeEffect(z, CreateChargeEffect(z, NULL, 0), 1);
  CreateSateliteElf(z, SATELITE_1, 0);
  CreateSateliteElf(z, SATELITE_2, 1);
  LoadZeroPalette(&z->s, GetZeroColor(z));
  RequestElementEffectGraphic((b4->status).element);
  Sonic_Init(z);
  Zero_Update(z);
#else
  INCCODE("asm/wip/Zero_Init.inc");
#endif
}

// 0x080292c0
SONIC_TRAMPOLINE_LOCAL(Zero_Update, SonicPatch_Zero_Update, 1820);
SONIC_PATCH void SonicPatch_Zero_Update(struct Zero* z) {
#if 1
  s32 x = (z->s).coord.x;
  s32 y = (z->s).coord.y;
  bool8 sonicOwned;

  if (!((z->s).flags & DISPLAY)) resetSateliteElfPosition(z);

  if (z->subtankFilledFrame > 0) {
    z->subtankFilledFrame--;
    if (z->subtankFilledFrame == 0) PlaySound(SE_SUBTANK_FILLED);
    return;
  }

  if ((z->unk_b4).sound == -1) {
    if (((z->s).mode[1] != ZERO_CYBER) && (gOverworld.sea < (z->s).coord.y - PIXEL(30))) {
      (z->unk_b4).sound = PlaySound(SE_IN_SEA);
    }
  } else if ((z->s).coord.y < gOverworld.sea) {
    StopSound((z->unk_b4).sound);
    (z->unk_b4).sound = -1;
  }

  (z->unk_b4).prevMode = (z->s).mode[1];
  (z->unk_b4).prevPhase = (z->s).mode[2];
  HandlePlayerInput(z);
  if ((z->body).hp != 0) {
    switch (RecoilFromFloor(z, &gZeroRanges[z->posture])) {
      case 1: {
        if (!Sonic_SpikeHit(z)) {
          InstantlyKilling(z);
        }
        break;
      }
      case 2: {
        Sonic_TriggerHurt(z, ((z->s).flags & X_FLIP) != 0);
        break;
      }
    }

    if ((z->body).hp != 0) {
      switch (RecoilFromHazards(z, &gZeroRanges[z->posture])) {
        case 1: {
          Sonic_TriggerHurt(z, ((z->s).flags & X_FLIP) != 0);
          break;
        }
        case 2: {
          if (!Sonic_SpikeHit(z)) {
            InstantlyKilling(z);
          }
          break;
        }
      }
      CheckZeroHazard(z);
    }
  }

  if (((z->s).mode[1] != ZERO_AIR) && ((z->s).mode[1] != ZERO_DAMAGED)) {
    (z->unk_b4).blownSpeed = 0;
  }

  if (z->unk_234 == 0) {
    if (((gOverworld.terrain.id & 0x7F) == STAGE_TWILIGHT_DESERT) && (FUN_080101a8() != 0)) {
      z->unk_234 = 16;
    }
  } else {
    z->unk_234--;
  }

  (z->unk_b4).prevCoord = (z->s).coord;
  z->prevMotion = MOTION_VALUE(z);
  z->motionCmdIdx = (z->s).motion.cmdIdx;
  z->motionDuration = (z->s).motion.duration;
  z->prevPosture = z->posture;
  z->posture = POSTURE_IDLE;
  if (((z->s).mode[1] != ZERO_DAMAGED) || ((z->s).mode[2] != 0)) {
    z->isGround = FALSE;
  }
  z->animDisabled = TRUE;

  // Pitfall death
  if ((z->body).hp != 0) {
    u8 action = (z->s).mode[1];
    if ((action != ZERO_DOOR_2D) && (action != ZERO_DOOR_3D) && (action != ZERO_TELEPORT)) {
      s32 y1 = (z->s).coord.y;
      s32 y2 = y1 - gZeroRanges[z->posture].h - PIXEL(8);
      if (((z->border).bottom < y2) || (IsVoidSpace((z->s).coord.x, y1) && IsVoidSpace((z->s).coord.x, y2))) {
        metatile_attr_t attr = GetGroundMetatileAttr((z->s).coord.x, (z->s).coord.y - PIXEL(30));
        // Biraid / Birleaf lift Sonic out of pits (not antlion sand), as in vanilla
        if (!(attr & MTATTR_ANTTRAP) && ((SATELITE_1 == ELF_BIRAID) || (SATELITE_1 == ELF_BIRLEAF) || (SATELITE_2 == ELF_BIRAID) || (SATELITE_2 == ELF_BIRLEAF))) {
          (z->s).mode[1] = ZERO_FLOAT;
          (z->s).mode[2] = 0;
        } else {
          Sonic_TriggerDeath(z);
        }
      }
    }
  }

  if (z->unk_136 != 0) {
    u8 val = z->unk_136 & (1 << 7);
    if (z->unk_136 & (1 << 7)) {
      val = z->unk_136 ^ (1 << 7);
    }
    z->unk_136 = val;
  }

  sonicOwned = (((z->s).mode[1] == ZERO_GROUND) || ((z->s).mode[1] == ZERO_AIR) || ((z->s).mode[1] == ZERO_WALL));

  if (sonicOwned) {
    Sonic_Update(z);
  } else {
    (sHandlePlayerInputs[(z->s).mode[1]])(z);
    if (((z->s).mode[1] != ZERO_DAMAGED) && ((z->body).hp == 0)) {
      (z->s).mode[1] = ZERO_DAMAGED, (z->s).mode[2] = 0;
    }
    (sZeroUpdates[(z->s).mode[1]])(z);
    Sonic_Update(z);
  }

  z->unk_12e = 0xFF;
  (z->restriction).move = FALSE;
  (z->restriction).dash = FALSE;
  (z->restriction).shield = FALSE;
  (z->restriction).b3 = FALSE;
  z->chargeSaber = 0;
  (z->restriction).b6 = FALSE;
  z->rodID = 0xFF;
  z->unk_127 = 0xFF;
  if (z->rodToggle != 0) z->rodToggle--;
  (z->restriction).mainCharge = (z->restriction).subCharge = FALSE;

  if (((z->s).mode[1] != ZERO_DOOR_2D) && ((z->s).mode[1] != ZERO_DOOR_3D) && ((z->s).mode[1] != ZERO_TELEPORT)) {
    if (PushoutByBorder(z, &gZeroRanges[z->posture], TRUE)) {
      Sonic_TriggerDeath(z);
      (z->s).coord.x = x, (z->s).coord.y = y;
    }
  }

  if (!z->ripple) {
    if (gOverworld.sea < (z->s).coord.y - (gZeroRanges[z->posture].h / 2)) {
      if ((z->s).coord.y - gZeroRanges[z->posture].h < gOverworld.sea) {
        CreateRipple(z, 1);
      }
    } else if (gOverworld.sea < (z->s).coord.y) {
      CreateRipple(z, 0);
    }
  }
  z->canSplashJump = FALSE;
  if ((((z->input).raw & INPUT_DISABLED) == 0) && ((z->body).hp != 0)) {
    s32 dx = abs(x - (z->s).coord.x);
    if (dx > PIXEL(24)) {
      Sonic_TriggerDeath(z);
      (z->s).coord.x = x, (z->s).coord.y = y;
    }
  }
  if (z->pushedOut && ((z->body).hp != 0)) {
    s32 dy = abs(y - (z->s).coord.y);
    if (dy > PIXEL(24)) {
      Sonic_TriggerDeath(z);
      (z->s).coord.x = x, (z->s).coord.y = y;
    }
  }

  setStageElfFlags(z);
  z->unk_149 = 0;
  (z->unk_b4).deltaX = (z->s).coord.x - x;
#else
  INCCODE("asm/wip/Zero_Update.inc");
#endif
}

// 0x080299dc
static void Zero_Die(void* _) {}

// 0x080299e0
static void Zero_Disappear(struct Zero* z) {
  s16 n = (s16)z->unk_b4.sound;
  if (n != MUS_NONE) {
    StopSound(n);
    z->unk_b4.sound = MUS_NONE;
  }
  RemovePlayer((struct Entity*)z);
}

// 0x08029a10
// Sonic collision handler (combat hits + Ring scatter damage)
SONIC_TRAMPOLINE_LOCAL(onCollision, SonicPatch_onCollision, 156);
SONIC_PATCH void SonicPatch_onCollision(struct Body* body, Coords32* r1 UNUSED, Coords32* r2 UNUSED) {
  struct Zero* z = (struct Zero*)body->parent;
  Sonic_OnCollision(z, body);
}

// ------------------------------------------------------------------------------------------------------------------------------------

void HandlePlayerInput_Ground(struct Zero* z);
void HandlePlayerInput_Air(struct Zero* z);
void HandlePlayerInput_Wall(struct Zero* z);
void HandlePlayerInput_Ladder(struct Zero* z);
void HandlePlayerInput_Damaged(struct Zero* z);
void HandlePlayerInput_Door2D(struct Zero* z);
void HandlePlayerInput_Door3D(struct Zero* z);
void HandlePlayerInput_Mode7(struct Zero* z);
void HandlePlayerInput_Float(struct Zero* z);
void HandlePlayerInput_Talk(struct Zero* z);
void HandlePlayerInput_Teleport(struct Zero* z);
void HandlePlayerInput_Cyber(struct Zero* z);

// clang-format off
// 01 xx nn nn
static const ZeroFunc sHandlePlayerInputs[12] = {
    [ZERO_GROUND] =    HandlePlayerInput_Ground,
    [ZERO_AIR] =       HandlePlayerInput_Air,
    [ZERO_WALL] =      HandlePlayerInput_Wall,
    [ZERO_LADDER] =    HandlePlayerInput_Ladder, 
    [ZERO_DAMAGED] =   HandlePlayerInput_Damaged,
    [ZERO_DOOR_2D] =   HandlePlayerInput_Door2D,
    [ZERO_DOOR_3D] =   HandlePlayerInput_Door3D,
    [ZERO_BINDED] =    HandlePlayerInput_Mode7,
    [ZERO_FLOAT] =     HandlePlayerInput_Float,
    [ZERO_TALK] =      HandlePlayerInput_Talk,
    [ZERO_TELEPORT] =  HandlePlayerInput_Teleport,
    [ZERO_CYBER] =     HandlePlayerInput_Cyber,
};
// clang-format on

// ------------------------------------------------------------------------------------------------------------------------------------

// clang-format off
// 01 xx nn nn
static const ZeroFunc sZeroUpdates[12] = {
    [ZERO_GROUND] =    zeroNeutral2,
    [ZERO_AIR] =       zeroAir2,
    [ZERO_WALL] =      zeroWall2,
    [ZERO_LADDER] =    zeroLadder2,
    [ZERO_DAMAGED] =   zeroDamaged,
    [ZERO_DOOR_2D] =   zeroDoor2D,
    [ZERO_DOOR_3D] =   zeroDoor3D,
    [ZERO_BINDED] =    zeroMode7,
    [ZERO_FLOAT] =     zeroFloat,
    [ZERO_TALK] =      zeroTalk,
    [ZERO_TELEPORT] =  zeroTeleport,
    [ZERO_CYBER] =     zeroCyberDoor,
}; // 0x0835e420
// clang-format on

// ------------------------------------------------------------------------------------------------------------------------------------

void ZeroAttack_Ground(struct Zero* z);
void ZeroAttack_Air(struct Zero* z);
void ZeroAttack_Wall(struct Zero* z);
void ZeroAttack_Ladder(struct Zero* z);

// clang-format off
// 01 xx nn nn
static const ZeroFunc sZeroAttacks[4] = {
    [ZERO_GROUND] =    ZeroAttack_Ground,
    [ZERO_AIR] =       ZeroAttack_Air,
    [ZERO_WALL] =      ZeroAttack_Wall,
    [ZERO_LADDER] =    ZeroAttack_Ladder,
};
// clang-format on

// --------------------------------------------

// clang-format off
const ZeroRoutine gZeroRoutine = {
  [ENTITY_INIT] =       (void*)Zero_Init,
  [ENTITY_UPDATE] =     (void*)Zero_Update,
  [ENTITY_DIE]  =       (void*)Zero_Die,
  [ENTITY_DISAPPEAR] =  (void*)Zero_Disappear,
  [ENTITY_EXIT] =       (void*)DeleteEntity,
};
// clang-format on

// --------------------------------------------
