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
// Rank: each hit adds mission damage; rings held at clear refund it (see sonic.h).

#include "sonic.h"

#include "global.h"
#include "score.h"
#include "stagerun.h"
#include "sound.h"
#include "constants/armor.h"
#include "constants/constants.h"

#define HEAD_CHIP_AUTOCHARGE 1
#define HEAD_CHIP_AUTORECOVER 2

#define REGEN_INTERVAL 180
#define REGEN_MAX_RINGS 50
#define BOSS_DROP_RINGS 16

bool8 Sonic_HasHead(struct Zero* z, u8 chip) {
  return ((z->unk_b4).status.head == chip) ? TRUE : FALSE;
}

bool8 Sonic_HasBody(struct Zero* z, u8 chip) {
  u8 body = ((z->unk_b4).status.body);
  if (body == chip) {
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
    PlaySound(SE_NOTIFICATION);
  }
}

// Rings held when the mission is cleared pay back hits taken (rank) and add score
static void updateRankBonus(void) {
  u32 refund;
  if (gSonic.rankBonusDone || !(gStageRun.missionStatus & MISSION_SUCCESS)) {
    return;
  }
  gSonic.rankBonusDone = TRUE;
  refund = (gSonic.rings / SONIC_RANK_RINGS) * SONIC_RANK_HIT_DAMAGE;
  gScore.totalDamage = (gScore.totalDamage > refund) ? (gScore.totalDamage - refund) : 0;
  Sonic_AddScore(gSonic.rings * 100);
}

void Sonic_UpdateChips(struct Zero* z) {
  updateRankBonus();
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
  if (!Sonic_HasFoot(z, FOOT_CHIP_SPIKE)) {
    return FALSE;
  }
  if ((gSonic.state == SM_DEAD) || (gSonic.state == SM_HURT) || (gSonic.invulnTimer > 0)) {
    return TRUE;
  }
  if (gSonic.rings > 0) {
    Sonic_TriggerHurt(z, !gSonic.facingLeft);
    return TRUE;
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
