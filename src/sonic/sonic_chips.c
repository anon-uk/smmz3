// Sonic and the MMZ3 chips (Head / Body / Foot) plus boss rewards.
//
// Head  AUTO CHARGE   Spin Dash starts fully charged
//       AUTO RECOVER  +1 ring every 3 seconds (up to 50)
//       QUICK CHARGE  Spin Dash charges twice as fast
// Body  LIGHT         Higher jump
//       ABSORBER      No knockback when hit
//       THUNDER       Thunder element + Thunder Jump (A in air with no target) + ring magnet
//       FLAME         Flame element + Fire Boost (stronger, longer air dash)
//       ICE           Ice element + Ice Stomp (Down+B in air)
//       PROTO         Attacks deal 50% more damage
//       ULTIMA        All three elemental moves (no element)
// Foot  SPLASH/FROG   Full speed and jump under water
//       DOUBLE        A second air action per jump
//       SHADOW        No damage while attacking (rolling, dashing, ...)
//       QUICK         Higher top speed and acceleration
//       SPIKE         Spikes and deadly hazards hurt instead of killing
//       ULTIMA        Splash + Double + Shadow + Quick + Spike
//
// Bosses scatter rings and give a 1-up when defeated.
// Cyber Elves: Sonic's HP is always full, so healing (life pickups, healing
// elves, Sub Tanks) gives rings instead, and max-HP elves (Nurse, Martina)
// raise the starting rings.
// Other elves: Putite (spikes never kill), Balette (top speed), Kwappa (lighter
// gravity), Gambul (no knockback), Mailla/Miulla (half ring loss), Biraid/
// Birleaf (lift out of pits, in zero.c), Maya (vanilla ladder code).
// EX Skills (equipped in the menu) unlock Sonic upgrades:
//   Laser Shot: Thunder Jump + ring magnet   Burst Shot: Fire Boost   Blizzard Arrow: Ice Stomp
//   V-Shot: +50% homing range                Gale Attack: +25% top speed
//   Sundering Fist: Drop Dash                Split Heavens: Rising Spin (Up+B)
//   Throw Blade: +25% Spin Dash              Thousand Slash: faster homing
//   Soul Launcher: +1 ring per hit           Crawl Shield: bigger Insta-Shield
//   Orbit Shield: blocks one hit per life
// Rank: each hit adds mission damage; rings held at clear refund it (see sonic.h).
// Tails, Knuckles and Amy get their own versions of Sonic's moves:
//   Thunder  Tails' tails shock enemies in flight, Knuckles glides faster,
//            Amy's hammer jump goes higher
//   Flame    Tails gets the Fire Boost air dash, Knuckles' uppercut goes twice as
//            high, Amy's leap is faster and attacks
//   Split Heavens (Up+B)  Knuckles uppercuts at once, Amy hammer-jumps higher
//   Sundering Fist  Amy lands in an attacking skid instead of a roll
//   Throw Blade     Amy's leap is 25% faster
//   V-Shot          Tails flies 50% longer, Knuckles' dashing punch goes further,
//                   Amy's air hammer and swirl reach further
//   Thousand Slash  Tails flies faster, Knuckles glides and climbs faster,
//                   Amy gets a third hammer swing

#include "sonic.h"
#include "constants/cyberelf.h"

#include "global.h"
#include "definition.h"
#include "zero.h"
#include "score.h"
#include "stagerun.h"
#include "sound.h"
#include "constants/armor.h"
#include "constants/constants.h"
#include "constants/exskill.h"

#define HEAD_CHIP_AUTOCHARGE 1
#define HEAD_CHIP_AUTORECOVER 2

#define REGEN_INTERVAL 180
#define REGEN_MAX_RINGS 50
#define BOSS_DROP_RINGS 16

bool8 Sonic_HasHead(struct Zero* z, u8 chip) {
  return ((z->unk_b4).status.head == chip) ? TRUE : FALSE;
}

bool8 Sonic_HasEx(struct Zero* z, u8 id) {
  return ((z->unk_b4).status.exSkill & (1 << id)) ? TRUE : FALSE;
}

bool8 Sonic_HasBody(struct Zero* z, u8 chip) {
  u8 body = ((z->unk_b4).status.body);
  if (body == chip) {
    return TRUE;
  }
  // The elemental buster EX Skills give the elemental moves too
  if (((chip == BODY_CHIP_THUNDER) && Sonic_HasEx(z, EXSKILL_ID_LASER)) ||
      ((chip == BODY_CHIP_FLAME) && Sonic_HasEx(z, EXSKILL_ID_BURST)) ||
      ((chip == BODY_CHIP_ICE) && Sonic_HasEx(z, EXSKILL_ID_BLIZZ))) {
    return TRUE;
  }
  // Ultima body has every elemental move
  if ((body == BODY_CHIP_ULTIMA) && ((chip == BODY_CHIP_THUNDER) || (chip == BODY_CHIP_FLAME) || (chip == BODY_CHIP_ICE))) {
    return TRUE;
  }
  return FALSE;
}

bool8 Sonic_HasFoot(struct Zero* z, u8 chip) {
  u8 foot = (z->unk_b4).status.foot;
  if (foot == chip) {
    return TRUE;
  }
  if ((chip == FOOT_CHIP_SPLASH) && (foot == FOOT_CHIP_FROG)) {
    return TRUE;
  }
  if ((foot == FOOT_CHIP_ULTIMA) &&
      ((chip == FOOT_CHIP_SPLASH) || (chip == FOOT_CHIP_DOUBLE) || (chip == FOOT_CHIP_SHADOW) || (chip == FOOT_CHIP_QUICK) ||
       (chip == FOOT_CHIP_SPIKE))) {
    return TRUE;
  }
  return FALSE;
}

u8 Sonic_ChipElement(struct Zero* z) {
  switch ((z->unk_b4).status.body) {
    case BODY_CHIP_THUNDER:
      return ELEMENT_THUNDER;
    case BODY_CHIP_FLAME:
      return ELEMENT_FLAME;
    case BODY_CHIP_ICE:
      return ELEMENT_ICE;
    default:
      return ELEMENT_NONE;
  }
}

bool8 Sonic_CanAirAction(struct Zero* z) {
  if (!gSonic.airActionUsed) {
    return TRUE;
  }
  return (Sonic_HasFoot(z, FOOT_CHIP_DOUBLE) && !gSonic.airActionDouble) ? TRUE : FALSE;
}

// Marks one air action as used; FALSE if none is left
bool8 Sonic_ConsumeAirAction(struct Zero* z) {
  if (!gSonic.airActionUsed) {
    gSonic.airActionUsed = TRUE;
    return TRUE;
  }
  if (Sonic_HasFoot(z, FOOT_CHIP_DOUBLE) && !gSonic.airActionDouble) {
    gSonic.airActionDouble = TRUE;
    return TRUE;
  }
  return FALSE;
}

// Quick foot chip or Balette (cheetah elf): higher top speed
bool8 Sonic_QuickFeet(struct Zero* z) {
  return Sonic_HasFoot(z, FOOT_CHIP_QUICK) || IsElfUsed(z, ELF_BALETTE);
}

bool8 Sonic_RingMagnet(struct Zero* z) {
  return Sonic_HasBody(z, BODY_CHIP_THUNDER);
}

static void updateBossDrops(struct Zero* z) {
  struct Entity* e;
  u32 i;

  if (gBossHeaderPtr == NULL) {
    return;
  }
  // The list ends at the header's tail sentinel, not NULL
  for (e = gBossHeaderPtr->head; (e != NULL) && (e != (struct Entity*)&gBossHeaderPtr->tail); e = e->next) {
    bool8 done = FALSE;
    if (e->mode[0] != ENTITY_DIE) {
      continue;
    }
    for (i = 0; i < gSonic.bossDropCount; i++) {
      if (gSonic.bossDropIDs[i] == e->uniqueID) {
        done = TRUE;
      }
    }
    if (done || (gSonic.bossDropCount >= ARRAY_COUNT(gSonic.bossDropIDs))) {
      continue;
    }
    gSonic.bossDropIDs[gSonic.bossDropCount++] = e->uniqueID;

    Sonic_SpawnDroppedRings(&e->coord, BOSS_DROP_RINGS);
    if ((gScore.total != NULL) && (gScore.total->extraLife < 99)) {
      gScore.total->extraLife++;
    }
    Sonic_AddScore(5000);
    Sonic_PlaySfx(SONIC_SFX_ITEM_BOX);
  }
}

// Rings held when the mission is cleared pay back hits taken (rank) and add score
static void updateRankBonus(void) {
  u32 refund;
  if (gSonic.rankBonusDone || !(gStageRun.missionStatus & MISSION_SUCCESS)) {
    return;
  }
  gSonic.rankBonusDone = TRUE;
  gSonic.clearRings = gSonic.rings;
  refund = (gSonic.rings / SONIC_RANK_RINGS) * SONIC_RANK_HIT_DAMAGE;
  gScore.totalDamage = (gScore.totalDamage > refund) ? (gScore.totalDamage - refund) : 0;
  Sonic_AddScore(gSonic.rings * 100);
}

static void updateLifeRecover(struct Zero* z);

void Sonic_UpdateChips(struct Zero* z) {
  updateRankBonus();
  updateLifeRecover(z);
  if (gSonic.state == SM_DEAD) {
    return;
  }
  if (Sonic_HasHead(z, HEAD_CHIP_AUTORECOVER) && (gSonic.rings < REGEN_MAX_RINGS)) {
    if (++gSonic.regenTimer >= REGEN_INTERVAL) {
      gSonic.regenTimer = 0;
      Sonic_AddRings(z, 1);
    }
  } else {
    gSonic.regenTimer = 0;
  }
  updateBossDrops(z);
}

// Called where vanilla kills the player instantly (spike floors, deadly
// hazards). With the Spike foot chip it is a normal hit that never kills
// (with no rings Sonic is only knocked back) and TRUE is returned; otherwise
// FALSE and the caller kills as usual.
bool8 Sonic_SpikeHit(struct Zero* z) {
  if ((gSonic.state == SM_DEAD) || (gSonic.state == SM_HURT) || (gSonic.invulnTimer > 0)) {
    return TRUE;
  }
  if (gSonic.invincTimer > 0) {
    return TRUE;
  }
  // Spikes and lava are a normal hit while Sonic holds rings or a shield
  if ((gSonic.rings > 0) || gSonic.itemShield) {
    Sonic_TriggerHurt(z, !gSonic.facingLeft);
    return TRUE;
  }
  // With no rings they kill, unless the Spike chip is equipped
  if (!Sonic_HasFoot(z, FOOT_CHIP_SPIKE) && !IsElfUsed(z, ELF_PUTITE)) {
    return FALSE;
  }
  AddMissionDamage(SONIC_RANK_HIT_DAMAGE);
  gSonic.state = SM_HURT;
  gSonic.invulnTimer = SONIC_INVULN_FRAMES;
  gSonic.groundSpeed = 0;
  gSonic.spindashRev = 0;
  gSonic.homingTarget = NULL;
  (z->s).d.x = gSonic.facingLeft ? SONIC_HURT_VX : -SONIC_HURT_VX;
  (z->s).d.y = SONIC_HURT_VY;
  (z->s).mode[1] = ZERO_AIR;
  (z->s).mode[2] = 0;
  (z->body).invincibleTime = SONIC_INVULN_FRAMES;
  Sonic_PlaySfx(SONIC_SFX_HURT);
  return TRUE;
}

// 10 rings, +5 for every 4 HP that elves add to Zero's 16 (Martina doubles it)
u16 Sonic_StartRings(struct Zero* z) {
  s32 extra = (s32)GetMaxHP(z) - 16;
  if (extra < 0) {
    extra = 0;
  }
  return SONIC_START_RINGS + (extra / 4) * 5;
}

// Healing requested by elves or pickups becomes rings
static void updateLifeRecover(struct Zero* z) {
  if (gLifeRecoverAmount != 0) {
    Sonic_AddRings(z, (u16)gLifeRecoverAmount);
    gLifeRecoverAmount = 0;
    PlaySound(SE_HP_RECOVER);
  }
}

// Orbit Shield EX Skill: the first hit of each life only costs the shield
bool8 Sonic_OrbitShieldBlock(struct Zero* z) {
  if (!Sonic_HasEx(z, EXSKILL_ID_ORBIT) || !gSonic.orbitShield) {
    return FALSE;
  }
  gSonic.orbitShield = FALSE;
  gSonic.invulnTimer = SONIC_INVULN_FRAMES / 2;
  (z->body).hp = GetMaxHP(z);
  (z->body).invincibleTime = SONIC_INVULN_FRAMES / 2;
  Sonic_PlaySfx(SONIC_SFX_SHIELD);
  return TRUE;
}
