#include "sonic.h"

#include "gfx.h"
#include "global.h"
#include "motion.h"
#include "overworld.h"
#include "renderer.h"
#include "score.h"
#include "sound.h"
#include "sprite.h"
#include "stagerun.h"

extern const struct Graphic gSonicGraphicHeader_RING[];
extern const struct MetaspriteHeader gSonicMetaSprite_RING[];

// Classic Sonic ring scatter angle velocities (8.8 fixed point, symmetric fan)
static const s16 sRingScatterVel[SONIC_MAX_SCATTER_RINGS][2] = {
  {  0x0180, -0x03C0 },
  { -0x0180, -0x03C0 },
  {  0x02C0, -0x0340 },
  { -0x02C0, -0x0340 },
  {  0x0380, -0x0240 },
  { -0x0380, -0x0240 },
  {  0x03C0, -0x0100 },
  { -0x03C0, -0x0100 },
  {  0x00C0, -0x0200 },
  { -0x00C0, -0x0200 },
  {  0x01A0, -0x01C0 },
  { -0x01A0, -0x01C0 },
  {  0x0240, -0x0140 },
  { -0x0240, -0x0140 },
  {  0x0280, -0x0080 },
  { -0x0280, -0x0080 },
};

static u8 sRingVramFrame;

void Sonic_ResetStageState(void) {
  s32 i;
  gSonic.rings = 0;
  gSonic.nextExtraLifeRings = 100;
  gSonic.stageTimerFrames = 0;
  gSonic.enemyChain = 0;
  gSonic.invulnTimer = 0;
  gSonic.hitBounceTimer = 0;
  sRingVramFrame = 0;
  for (i = 0; i < SONIC_MAX_SCATTER_RINGS; i++) {
    gSonic.scatteredRings[i].active = FALSE;
  }
}

void Sonic_AddScore(u32 points) {
  gSonic.score += points;
  if (gSonic.score > 999999) {
    gSonic.score = 999999;
  }
}

void Sonic_AddRings(struct Zero* z, u16 amount) {
  gSonic.rings += amount;
  if (gSonic.rings > 999) {
    gSonic.rings = 999;
  }
  Sonic_AddScore((u32)amount * 10);
  PlaySound(SE_GAIN_ECRYSTAL);

  // 100 Rings = Extra Life!
  if ((z != NULL) && (gSonic.rings >= gSonic.nextExtraLifeRings)) {
    gSonic.nextExtraLifeRings += 100;
    if ((gScore.total != NULL) && (gScore.total->extraLife < 99)) {
      gScore.total->extraLife++;
    }
    PlaySound(SE_SUBTANK_FILLED);
  }
}

void Sonic_ScatterRings(struct Zero* z) {
  s32 count;
  s32 i;

  count = gSonic.rings;
  if (count > SONIC_MAX_SCATTER_RINGS) {
    count = SONIC_MAX_SCATTER_RINGS;
  }
  gSonic.rings = 0;
  gSonic.nextExtraLifeRings = 100;

  for (i = 0; i < SONIC_MAX_SCATTER_RINGS; i++) {
    struct ScatteredRing* r = &gSonic.scatteredRings[i];
    if (i < count) {
      r->active = TRUE;
      r->coord.x = (z->s).coord.x;
      r->coord.y = (z->s).coord.y - PIXEL(14);
      r->vx = sRingScatterVel[i][0];
      r->vy = sRingScatterVel[i][1];
      r->timer = SONIC_RING_LIFETIME;
      r->animFrame = (u8)(i & 3);
      InitNonAffineSprite(&r->spr, (struct MetaspriteHeader*)gSonicMetaSprite_RING, &r->coord);
      r->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
      r->spr.oam.paletteNum = 0;
      r->spr.oam.priority = 1;
      r->spr.xflip = FALSE;
      r->spr.yflip = FALSE;
    } else {
      r->active = FALSE;
    }
  }
}

void Sonic_UpdateScatteredRings(struct Zero* z) {
  s32 i;
  bool8 anyActive = FALSE;
  u8 sharedFrame = (u8)((gSonic.hudFlashFrame >> 2) & 3);

  for (i = 0; i < SONIC_MAX_SCATTER_RINGS; i++) {
    struct ScatteredRing* r = &gSonic.scatteredRings[i];
    s32 dx;
    s32 dy;
    metatile_attr_t attr;

    if (!r->active) {
      continue;
    }
    anyActive = TRUE;

    if (r->timer == 0) {
      r->active = FALSE;
      continue;
    }
    r->timer--;

    // Gravity and movement
    r->vy += 0x0018;  // Sonic scattered ring gravity
    if (r->vy > 0x0500) {
      r->vy = 0x0500;
    }
    r->coord.x += r->vx;
    r->coord.y += r->vy;

    // Floor bounce
    if (r->vy > 0) {
      attr = GetGroundMetatileAttr(r->coord.x, r->coord.y + PIXEL(6));
      if (attr != 0) {
        r->vy = -(r->vy * 3) / 4;
        if (r->vy > -0x0080) {
          r->vy = -0x0080;
        }
        r->coord.y -= PIXEL(2);
      }
    }

    // Wall bounce
    if (r->vx != 0) {
      s32 probeX = r->coord.x + ((r->vx > 0) ? PIXEL(6) : -PIXEL(6));
      attr = GetGroundMetatileAttr(probeX, r->coord.y);
      if ((attr & 0x0F) == 1) {
        r->vx = -r->vx;
      }
    }

    // Re-collection check after pickup delay
    if ((r->timer <= (SONIC_RING_LIFETIME - SONIC_RING_PICKUP_DELAY)) && (gSonic.state != SM_HURT) && (gSonic.state != SM_DEAD)) {
      dx = r->coord.x - (z->s).coord.x;
      dy = r->coord.y - ((z->s).coord.y - PIXEL(14));
      if (dx < 0) dx = -dx;
      if (dy < 0) dy = -dy;
      if ((dx < PIXEL(16)) && (dy < PIXEL(20))) {
        r->active = FALSE;
        Sonic_AddRings(z, 1);
        continue;
      }
    }

    // Flicker when about to disappear
    if ((r->timer > 60) || ((r->timer & 2) != 0)) {
      r->spr.spriteIdx = sharedFrame;
      r->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
      r->spr.oam.paletteNum = 0;
      if (gStageRun.renderer != NULL) {
        Renderer_SendTask(gStageRun.renderer, (void*)&r->spr, 1, 8);
      }
    }
  }

  // Upload active ring frame to OBJ VRAM tiles 28..31 (4 tiles = 128 bytes)
  if (anyActive && (sRingVramFrame != (u8)(sharedFrame + 1))) {
    sRingVramFrame = (u8)(sharedFrame + 1);
    RequestGraphicTransfer((void*)&gSonicGraphicHeader_RING[sharedFrame], (void*)(SONIC_RING_VRAM_TILE * 32 + 0x10000));
  }
}

void Sonic_TriggerHurt(struct Zero* z, bool8 hitFromRight) {
  if ((gSonic.invulnTimer > 0) || (gSonic.state == SM_HURT) || (gSonic.state == SM_DEAD)) {
    return;
  }

  if (gSonic.rings > 0) {
    // Classic Sonic Ring Scatter + Knockback!
    Sonic_ScatterRings(z);
    gSonic.state = SM_HURT;
    gSonic.invulnTimer = SONIC_INVULN_FRAMES;
    gSonic.groundSpeed = 0;
    gSonic.spindashRev = 0;
    gSonic.comboStep = 0;
    gSonic.airActionUsed = FALSE;
    gSonic.homingTarget = NULL;
    (z->s).d.x = hitFromRight ? -SONIC_HURT_VX : SONIC_HURT_VX;
    (z->s).d.y = SONIC_HURT_VY;
    (z->s).mode[1] = ZERO_AIR;
    (z->s).mode[2] = 0;
    // Keep MMZ3 HP alive so Zero doesn't die!
    (z->body).hp = GetMaxHP(z);
    (z->body).invincibleTime = SONIC_INVULN_FRAMES;
    PlaySound(SE_ZERO_STUN);
  } else {
    // 0 Rings -> Classic Sonic Death!
    Sonic_TriggerDeath(z);
  }
}

void Sonic_TriggerDeath(struct Zero* z) {
  if (gSonic.state == SM_DEAD) {
    return;
  }
  gSonic.state = SM_DEAD;
  gSonic.deadTimer = 0;
  gSonic.groundSpeed = 0;
  gSonic.spindashRev = 0;
  gSonic.homingTarget = NULL;
  (z->s).d.x = 0;
  (z->s).d.y = -0x0500;
  (z->body).hp = 0;
  (z->s).mode[1] = ZERO_DAMAGED;
  (z->s).mode[2] = 0;
  PlaySound(SE_ZERO_DEATH);
}
