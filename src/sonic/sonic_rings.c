#include "sonic.h"
#include "constants/cyberelf.h"
#include "constants/armor.h"

#include "gfx.h"
#include "global.h"
#include "overworld.h"
#include "pickup.h"
#include "score.h"
#include "sound.h"
#include "stagerun.h"
#include "zero.h"

extern const struct Graphic gSonicGraphicHeader_RING[];
extern const struct MetaspriteHeader gSonicMetaSprite_RING[];
extern const struct Graphic gSonicGraphicHeader_RINGBOX[];
extern const struct MetaspriteHeader gSonicMetaSprite_RINGBOX[];
extern const u16 gSonicItemPalette[16];
extern const struct Graphic gSonicItemIconGfx[];
extern const struct Graphic* const gSonicShieldGfx[6];
extern const struct Graphic* const gSonicInvincGfx[6];
extern const struct MetaspriteHeader gSonicAuraMetaSprite[];

// SA1 Sound Effect headers (src/sonic/sonic_sfx.s)
struct SongHeader;
struct MusicPlayerInfo;
extern struct SongHeader* const gSonicSfxHeaders[SONIC_SFX_COUNT];
extern void MPlayStart(struct MusicPlayerInfo* mplayInfo, struct SongHeader* songHeader);

// MMZ3 m4a music players used for SFX (1-2 tracks each)
extern struct MusicPlayerInfo gMPlayInfo_03;
extern struct MusicPlayerInfo gMPlayInfo_06;
extern struct MusicPlayerInfo gMPlayInfo_09;

// 0 means not yet uploaded; 1..4 means frame (val - 1) is in OBJ VRAM
static u8 sRingVramFrame;
static u8 sRingBoxVramLoaded;
static struct Sprite sRingBoxSprites[10];
static struct Sprite sAuraSprite;
static Coords32 sAuraCoord;
static u8 sAuraVramFrame;

// ============================================================================
// Authentic Sonic Advance 1 Sound Effect Playback (via MMZ3's m4a engine)
// ============================================================================
void Sonic_PlaySfx(u8 sfxId) {
  struct SongHeader* hdr;
  if (sfxId >= SONIC_SFX_COUNT) {
    return;
  }
  hdr = gSonicSfxHeaders[sfxId];
  if (hdr == NULL) {
    return;
  }
  // Use gMPlayInfo_09 (2 tracks) for stereo/2-track SFX (Ring, Rings Lost),
  // gMPlayInfo_03 for jump/spin/spindash, gMPlayInfo_06 for brake/hurt
  if ((sfxId == SONIC_SFX_RING) || (sfxId == SONIC_SFX_RINGS_LOST)) {
    MPlayStart(&gMPlayInfo_09, hdr);
  } else if ((sfxId == SONIC_SFX_BRAKE) || (sfxId == SONIC_SFX_HURT)) {
    MPlayStart(&gMPlayInfo_06, hdr);
  } else {
    MPlayStart(&gMPlayInfo_03, hdr);
  }
}

static void ensureRingPalette(void) {
  CpuFastCopy(gSonicRingPalette, &gPaletteManager.buf[256 + SONIC_RING_PAL_ID * 16], 32);
}

// ============================================================================
// Stage Ring & Score State
// ============================================================================
// Called on every (re)spawn: drop rings left in the previous stage/life and
// force the ring graphics to be uploaded again (stage loads overwrite OBJ VRAM).
void Sonic_ResetStageObjects(void) {
  s32 i;
  sRingVramFrame = 0;
  gSonic.bossDropCount = 0;
  gSonic.rankBonusDone = FALSE;
  gSonic.orbitShield = TRUE;
  gSonic.dropDash = 0;
  gSonic.regenTimer = 0;
  gSonic.airActionDouble = FALSE;
  sRingBoxVramLoaded = 0;
  sAuraVramFrame = 0;
  gSonic.itemShield = FALSE;
  gSonic.invincTimer = 0;
  for (i = 0; i < SONIC_MAX_SCATTER_RINGS; i++) {
    gSonic.scatteredRings[i].active = FALSE;
  }
  for (i = 0; i < SONIC_MAX_RINGBOX_POPUPS; i++) {
    gSonic.ringBoxPopups[i].active = FALSE;
  }
}

void Sonic_ResetStageState(void) {
  gSonic.rings = SONIC_START_RINGS;
  gSonic.nextExtraLifeRings = 100;
  gSonic.stageTimerFrames = 0;
  gSonic.invulnTimer = 0;
  gSonic.hitBounceTimer = 0;
  gSonic.enemyChain = 0;
  gSonic.deadTimer = 0;
  gSonic.hudFlashFrame = 0;
  Sonic_ResetStageObjects();
}

void Sonic_AddScore(u32 points) {
  gSonic.score += points;
  if (gSonic.score > 999999) {
    gSonic.score = 999999;
  }
}

void Sonic_AddRings(struct Zero* z, u16 amount) {
  u32 total = (u32)gSonic.rings + (u32)amount;
  if (total > 999) {
    total = 999;
  }
  gSonic.rings = (u16)total;
  Sonic_AddScore((u32)amount * 10);
  Sonic_PlaySfx(SONIC_SFX_RING);

  // Classic 100-ring Extra Life (1UP)
  while (gSonic.rings >= gSonic.nextExtraLifeRings) {
    gSonic.nextExtraLifeRings += 100;
    if ((gScore.total != NULL) && (gScore.total->extraLife < 99)) {
      gScore.total->extraLife++;
    }
    Sonic_PlaySfx(SONIC_SFX_ITEM_BOX);
  }
  (void)z;
}

// ============================================================================
// Scattered & Enemy-Dropped Bouncing SA1 Rings
// ============================================================================
static const s16 sRingAngles[16][2] = {
  {  0x01C0, -0x0480 }, { -0x01C0, -0x0480 },
  {  0x0320, -0x03A0 }, { -0x0320, -0x03A0 },
  {  0x0420, -0x0240 }, { -0x0420, -0x0240 },
  {  0x04A0, -0x00A0 }, { -0x04A0, -0x00A0 },
  {  0x0100, -0x0320 }, { -0x0100, -0x0320 },
  {  0x0240, -0x0280 }, { -0x0240, -0x0280 },
  {  0x0340, -0x0160 }, { -0x0340, -0x0160 },
  {  0x0180, -0x0520 }, { -0x0180, -0x0520 },
};

void Sonic_ScatterRings(struct Zero* z) {
  s32 count = (s32)gSonic.rings;
  s32 i;

  // Cap ring loss per hit to SONIC_MAX_SCATTER_RINGS (16) so players with
  // lots of rings don't lose all of them on a single hit!
  if (count > SONIC_MAX_SCATTER_RINGS) {
    count = SONIC_MAX_SCATTER_RINGS;
  }
  // Mailla / Miulla (damage down): a hit costs at most half as many rings
  if ((IsElfUsed(z, ELF_MAILLA) || IsElfUsed(z, ELF_MIULLA)) && (count > SONIC_MAX_SCATTER_RINGS / 2)) {
    count = SONIC_MAX_SCATTER_RINGS / 2;
  }
  gSonic.rings -= (u16)count;
  gSonic.ringsLost = (gSonic.ringsLost + count > 999) ? 999 : (gSonic.ringsLost + count);

  for (i = 0; i < SONIC_MAX_SCATTER_RINGS; i++) {
    gSonic.scatteredRings[i].active = FALSE;
  }

  for (i = 0; i < count; i++) {
    struct ScatteredRing* r = &gSonic.scatteredRings[i];
    r->active = TRUE;
    r->resting = FALSE;
    r->timer = SONIC_RING_LIFETIME;
    r->pickupDelay = 30;
    r->coord.x = (z->s).coord.x;
    r->coord.y = (z->s).coord.y - PIXEL(16);
    r->vx = (s32)sRingAngles[i & 15][0];
    r->vy = (s32)sRingAngles[i & 15][1];
    InitNonAffineSprite(&r->spr, (struct MetaspriteHeader*)gSonicMetaSprite_RING, &r->coord);
    r->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
    r->spr.oam.paletteNum = SONIC_RING_PAL_ID;
    r->spr.oam.priority = 1;
  }
}

void Sonic_SpawnDroppedRings(Coords32* coord, u8 count) {
  s32 spawned = 0;
  s32 i;

  if ((coord == NULL) || (count == 0)) {
    return;
  }

  for (i = 0; (i < SONIC_MAX_SCATTER_RINGS) && (spawned < (s32)count); i++) {
    struct ScatteredRing* r = &gSonic.scatteredRings[i];
    if (r->active) {
      continue;
    }
    r->active = TRUE;
    r->resting = FALSE;
    r->timer = SONIC_RING_LIFETIME;
    r->pickupDelay = 12;
    r->coord.x = coord->x;
    r->coord.y = coord->y - PIXEL(10);
    r->vx = (spawned & 1) ? -0x0140 - (spawned * 0x0040) : 0x0140 + (spawned * 0x0040);
    r->vy = -0x0380 - ((spawned & 1) * 0x0080);
    InitNonAffineSprite(&r->spr, (struct MetaspriteHeader*)gSonicMetaSprite_RING, &r->coord);
    r->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
    r->spr.oam.paletteNum = SONIC_RING_PAL_ID;
    r->spr.oam.priority = 1;
    spawned++;
  }
}

static void spawnRingBoxPopup(Coords32* coord) {
  s32 i;
  for (i = 0; i < SONIC_MAX_RINGBOX_POPUPS; i++) {
    struct RingBoxPopup* p = &gSonic.ringBoxPopups[i];
    if (!p->active) {
      p->active = TRUE;
      p->timer = 32;
      p->coord.x = coord->x;
      p->coord.y = coord->y - PIXEL(10);
      InitNonAffineSprite(&p->spr, (struct MetaspriteHeader*)gSonicMetaSprite_RING, &p->coord);
      p->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
      p->spr.oam.paletteNum = SONIC_RING_PAL_ID;
      p->spr.oam.priority = 1;
      return;
    }
  }
}

s32 CalcPushout_Up(s32 x, s32 y);

// Is there floor (terrain or a physics object) just under the ring's bottom edge?
// The ring metasprite draws 16x16 at (x-8, y-18), so the art's bottom edge
// is 2px above coord.y and its center 10px above.
#define RING_BOTTOM PIXEL(2)
#define RING_CENTER PIXEL(10)
static bool8 ringOnFloor(struct ScatteredRing* r) {
  s32 x = r->coord.x;
  s32 y = r->coord.y - RING_BOTTOM;
  if (GetGroundMetatileAttr(x, y) != 0) {
    return TRUE;
  }
  return (CalcPushout_Up(x, y) != y) ? TRUE : FALSE;
}

void Sonic_UpdateScatteredRings(struct Zero* z) {
  s32 i;
  bool8 anyRingVisible = FALSE;
  u8 sharedFrame = (u8)((gSonic.stageTimerFrames >> 2) & 3);

  // 1. Update bouncing scattered & enemy-dropped rings
  for (i = 0; i < SONIC_MAX_SCATTER_RINGS; i++) {
    struct ScatteredRing* r = &gSonic.scatteredRings[i];
    if (!r->active) {
      continue;
    }
    anyRingVisible = TRUE;

    if (r->timer == 0) {
      r->active = FALSE;
      continue;
    }
    r->timer--;
    if (r->pickupDelay > 0) {
      r->pickupDelay--;
    }

    // Thunder body chip: rings within 80px fly to Sonic
    if (Sonic_RingMagnet(z) && (r->pickupDelay == 0)) {
      s32 dx = (z->s).coord.x - r->coord.x;
      s32 dy = ((z->s).coord.y - PIXEL(14)) - (r->coord.y - RING_CENTER);
      if ((dx < PIXEL(80)) && (dx > -PIXEL(80)) && (dy < PIXEL(80)) && (dy > -PIXEL(80))) {
        r->vx = dx >> 3;
        r->vy = dy >> 3;
        r->coord.x += r->vx;
        r->coord.y += r->vy;
        goto collect;
      }
    }

    // Ring gravity & motion
    if (!r->resting) {
      r->vy += 0x0024;
    }
    if (r->vy > 0x0500) {
      r->vy = 0x0500;
    }
    r->coord.x += r->vx;

    // Fall in steps of at most 4px so thin floors aren't skipped
    {
      s32 rem = r->vy;
      bool8 landed = FALSE;
      while ((rem != 0) && !landed) {
        s32 step = (rem > PIXEL(4)) ? PIXEL(4) : ((rem < -PIXEL(4)) ? -PIXEL(4) : rem);
        r->coord.y += step;
        rem -= step;
        if ((step > 0) && ringOnFloor(r)) {
          landed = TRUE;
        }
      }
      if (landed) {
        // Lift the ring back onto the surface, then bounce or come to rest
        u32 n = 0;
        while (ringOnFloor(r) && (n++ < 16)) {
          r->coord.y -= PIXEL(1);
        }
        r->coord.y += PIXEL(1);
        r->vy = -((r->vy * 3) >> 2);
        if (r->vy > -0x0180) {
          r->vy = 0;
          r->resting = TRUE;
        }
        r->vx = (r->vx * 7) >> 3;
      } else if (r->resting && !ringOnFloor(r)) {
        // Floor went away (moving platform, slope): fall again
        r->resting = FALSE;
      }
      if (r->resting) {
        r->vy = 0;
        r->vx = (r->vx * 7) >> 3;
      }
    }

    // Bounce off walls
    if (r->vx != 0) {
      s32 probeX = (r->vx > 0) ? (r->coord.x + PIXEL(6)) : (r->coord.x - PIXEL(6));
      if ((GetGroundMetatileAttr(probeX, r->coord.y - RING_CENTER) & 0x0F) == 1) {
        r->vx = -r->vx;
      }
    }

  collect:
    // Check Sonic collection
    if ((r->pickupDelay == 0) && (gSonic.state != SM_HURT) && (gSonic.state != SM_DEAD)) {
      s32 dx = r->coord.x - (z->s).coord.x;
      s32 dy = (r->coord.y - RING_CENTER) - ((z->s).coord.y - PIXEL(14));
      if (dx < 0) dx = -dx;
      if (dy < 0) dy = -dy;
      if ((dx < PIXEL(16)) && (dy < PIXEL(20))) {
        r->active = FALSE;
        Sonic_AddRings(z, 1);
        continue;
      }
    }

    // Flicker during last 60 frames before vanishing
    if ((r->timer > 60) || ((r->timer & 2) == 0)) {
      r->spr.spriteIdx = sharedFrame;
      r->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
      r->spr.oam.paletteNum = SONIC_RING_PAL_ID;
      r->spr.xflip = FALSE;
      r->spr.yflip = FALSE;
      if (gStageRun.renderer != NULL) {
        Renderer_SendTask(gStageRun.renderer, (void*)&r->spr, 1, 8);
      }
    }
  }

  // 2. Update floating Ring Box reward icons
  for (i = 0; i < SONIC_MAX_RINGBOX_POPUPS; i++) {
    struct RingBoxPopup* p = &gSonic.ringBoxPopups[i];
    if (!p->active) {
      continue;
    }
    anyRingVisible = TRUE;
    if (p->timer == 0) {
      p->active = FALSE;
      continue;
    }
    p->timer--;
    if (p->timer > 12) {
      p->coord.y -= PIXEL(1);
    }
    if ((p->timer > 10) || ((p->timer & 2) == 0)) {
      p->spr.spriteIdx = sharedFrame;
      p->spr.oam.tileNum = SONIC_RING_VRAM_TILE;
      p->spr.oam.paletteNum = SONIC_RING_PAL_ID;
      p->spr.xflip = FALSE;
      p->spr.yflip = FALSE;
      if (gStageRun.renderer != NULL) {
        Renderer_SendTask(gStageRun.renderer, (void*)&p->spr, 1, 8);
      }
    }
  }

  // Upload active golden ring frame to OBJ VRAM tiles 48..51 (4 tiles = 128 bytes)
  if (anyRingVisible) {
    ensureRingPalette();
    if (sRingVramFrame != (u8)(sharedFrame + 1)) {
      sRingVramFrame = (u8)(sharedFrame + 1);
      RequestGraphicTransfer((void*)&gSonicGraphicHeader_RING[sharedFrame], (void*)(SONIC_RING_VRAM_TILE * 32 + 0x10000));
    }
  }
}

// ============================================================================
// Authentic Sonic Ring Boxes (Monitors) replacing stage-placed Health Packs!
// - Solid on top when walking/falling without attacking
// - Breakable by Jump/Spin, Roll, Spin Dash, Somersault, Slide, Air Dash, Homing
// - Bounces Sonic upward if broken from midair + spawns rising Ring icon + 10 Rings!
// ============================================================================
enum { ITEMBOX_RINGS, ITEMBOX_SHIELD, ITEMBOX_INVINCIBLE, ITEMBOX_ONEUP };

static void ensureItemPalette(void) {
  CpuFastCopy(gSonicItemPalette, &gPaletteManager.buf[256 + SONIC_ITEM_PAL_ID * 16], 32);
}

static void openItemBox(struct Zero* z, u8 type, Coords32* c) {
  switch (type) {
    case ITEMBOX_RINGS:
      spawnRingBoxPopup(c);
      Sonic_AddRings(z, 10);
      break;
    case ITEMBOX_SHIELD:
      gSonic.itemShield = TRUE;
      Sonic_PlaySfx(SONIC_SFX_SHIELD);
      break;
    case ITEMBOX_INVINCIBLE:
      gSonic.invincTimer = SONIC_INVINC_FRAMES;
      Sonic_PlaySfx(SONIC_SFX_ITEM_BOX);
      break;
    default:
      if ((gScore.total != NULL) && (gScore.total->extraLife < 99)) {
        gScore.total->extraLife++;
      }
      Sonic_PlaySfx(SONIC_SFX_ITEM_BOX);
      break;
  }
}

// Shield bubble / invincibility sparkles around Sonic (invincibility shows over the shield)
void Sonic_UpdateAura(struct Zero* z) {
  const struct Graphic* const* frames;
  u8 key;
  u8 frame;

  if (gSonic.invincTimer > 0) {
    gSonic.invincTimer--;
  }
  if ((z == NULL) || (gSonic.state == SM_DEAD)) {
    return;
  }
  if (gSonic.invincTimer > 0) {
    frames = gSonicInvincGfx;
    key = 0x10;
    if ((gSonic.invincTimer < 120) && (gSonic.invincTimer & 4)) {
      return;  // blink out at the end
    }
  } else if (gSonic.itemShield) {
    frames = gSonicShieldGfx;
    key = 0x00;
    if (gSonic.stageTimerFrames & 1) {
      return;  // the bubble is opaque: flicker it so Sonic shows through
    }
  } else {
    return;
  }
  frame = (gSonic.stageTimerFrames / 3) % 6;
  key |= frame;
  ensureItemPalette();
  if (sAuraVramFrame != (u8)(key + 1)) {
    sAuraVramFrame = (u8)(key + 1);
    RequestGraphicTransfer((void*)frames[frame], (void*)(SONIC_AURA_VRAM_TILE * 32 + 0x10000));
  }
  // The sprite keeps a pointer to its position, so it must outlive this call
  sAuraCoord = (z->s).coord;
  sAuraCoord.y -= PIXEL(16);
  InitNonAffineSprite(&sAuraSprite, (struct MetaspriteHeader*)gSonicAuraMetaSprite, &sAuraCoord);
  sAuraSprite.spriteIdx = 0;
  sAuraSprite.oam.tileNum = SONIC_AURA_VRAM_TILE;
  sAuraSprite.oam.paletteNum = SONIC_ITEM_PAL_ID;
  sAuraSprite.oam.priority = 1;
  sAuraSprite.xflip = FALSE;
  sAuraSprite.yflip = FALSE;
  if (gStageRun.renderer != NULL) {
    Renderer_SendTask(gStageRun.renderer, (void*)&sAuraSprite, 1, 8);
  }
}

void Sonic_UpdateRingBoxes(struct Zero* z) {
  struct EntityHeader* h = gPickupHeaderPtr;
  struct Entity* e;
  s32 sprIdx = 0;
  bool8 anyBox = FALSE;

  gSonic.onRingBox = FALSE;
  if (h == NULL) {
    return;
  }

  for (e = h->head; (e != (struct Entity*)&h->tail) && (e != NULL) && (sprIdx < 10); e = e->next) {
    Pickup* p = (Pickup*)e;
    u8 itemID;
    s32 dx;
    s32 dy;

    if (p->mode[0] != ENTITY_UPDATE) {
      continue;
    }
    // Pickup id 0 is MapItem; work[0] 0..2 are Life Energy (small/med/large)
    if (p->id != 0) {
      continue;
    }
    // Item boxes: life energy S/M/L become ring / shield / invincibility boxes,
    // the extra life a 1-UP box
    itemID = p->work[0];
    if (itemID == 5) {
      itemID = ITEMBOX_ONEUP;
    } else if (itemID > 2) {
      continue;
    }

    anyBox = TRUE;
    // Hide vanilla MMZ3 health pack sprite & disable its vanilla auto-pickup collision
    p->flags &= ~(DISPLAY | COLLIDABLE);

    InitNonAffineSprite(&sRingBoxSprites[sprIdx], (struct MetaspriteHeader*)gSonicMetaSprite_RINGBOX, &p->coord);
    sRingBoxSprites[sprIdx].spriteIdx = 0;
    sRingBoxSprites[sprIdx].oam.tileNum = SONIC_ITEM_VRAM_TILE + itemID * 4;
    sRingBoxSprites[sprIdx].oam.paletteNum = SONIC_ITEM_PAL_ID;
    sRingBoxSprites[sprIdx].oam.priority = 1;
    sRingBoxSprites[sprIdx].xflip = FALSE;
    sRingBoxSprites[sprIdx].yflip = FALSE;

    if (gStageRun.renderer != NULL) {
      Renderer_SendTask(gStageRun.renderer, (void*)&sRingBoxSprites[sprIdx], 1, 8);
    }
    sprIdx++;

    if ((z == NULL) || (gSonic.state == SM_DEAD)) {
      continue;
    }

    dx = p->coord.x - (z->s).coord.x;
    dy = (p->coord.y - PIXEL(8)) - ((z->s).coord.y - PIXEL(14));
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    // Standing on top (outside the break/landing box below, which ends 2px under the top)
    if ((dx < PIXEL(16)) && ((z->s).mode[1] == ZERO_GROUND) && ((z->s).coord.y == p->coord.y - PIXEL(16))) {
      gSonic.onRingBox = TRUE;  // keeps updateGround from dropping him off the box
    }

    if ((dx < PIXEL(16)) && (dy < PIXEL(20))) {
      if (Sonic_IsAttacking()) {
        // Break the Ring Box cleanly via ENTITY_DIE (MapItem_Die calls EXIT_BODY + DeleteEntity)!
        openItemBox(z, itemID, &p->coord);
        PlaySound(SE_ZAKO_STUN);
        SET_ITEM_ROUTINE(p, ENTITY_DIE);

        // Bounce Sonic upward if broken while airborne!
        if ((z->s).mode[1] == ZERO_AIR) {
          (z->s).d.y = SONIC_BOUNCE_VY;
          if (gSonic.state == SM_HOMING) {
            gSonic.state = SM_JUMP;
            gSonic.homingTarget = NULL;
          }
          gSonic.airActionUsed = FALSE;
        }
      } else {
        // Solid Monitor top: let Sonic stand on top of the Ring Box when not attacking!
        s32 boxTop = p->coord.y - PIXEL(16);
        if (((z->s).mode[1] == ZERO_AIR) && ((z->s).d.y >= 0) &&
            ((z->s).coord.y >= boxTop - PIXEL(4)) && ((z->s).coord.y <= boxTop + PIXEL(8))) {
          (z->s).coord.y = boxTop;
          (z->s).d.y = 0;
          (z->s).mode[1] = ZERO_GROUND;
          (z->s).mode[2] = 0;
          gSonic.airActionUsed = FALSE;
          gSonic.state = (gSonic.groundSpeed != 0) ? SM_WALK : SM_IDLE;
          gSonic.onRingBox = TRUE;
        }
      }
    }
  }

  if (anyBox) {
    ensureRingPalette();
    ensureItemPalette();
    // Re-upload now and then: menus and cutscenes can overwrite these OBJ tiles
    if (!sRingBoxVramLoaded || ((gSonic.stageTimerFrames & 63) == 0)) {
      sRingBoxVramLoaded = 1;
      RequestGraphicTransfer((void*)&gSonicItemIconGfx[0], (void*)(SONIC_ITEM_VRAM_TILE * 32 + 0x10000));
    }
  }
}

// ============================================================================
// Damage & Death
// ============================================================================
void Sonic_TriggerHurt(struct Zero* z, bool8 hitFromRight) {
  if ((gSonic.invulnTimer > 0) || (gSonic.state == SM_HURT) || (gSonic.state == SM_DEAD)) {
    return;
  }
  if (gSonic.invincTimer > 0) {
    return;
  }
  if (gSonic.itemShield) {
    // Item box shield: pops instead of costing rings
    gSonic.itemShield = FALSE;
    gSonic.invulnTimer = SONIC_INVULN_FRAMES;
    (z->body).hp = GetMaxHP(z);
    (z->body).invincibleTime = SONIC_INVULN_FRAMES;
    Sonic_PlaySfx(SONIC_SFX_RINGS_LOST);
    return;
  }
  if (Sonic_OrbitShieldBlock(z)) {
    return;
  }

  if ((gSonic.rings > 0) && (((z->unk_b4).status.body == BODY_CHIP_ABSORBER) || IsElfUsed(z, ELF_GAMBUL))) {
    // Absorber body chip: lose the rings but keep going (no knockback)
    Sonic_ScatterRings(z);
    AddMissionDamage(SONIC_RANK_HIT_DAMAGE);
    gSonic.invulnTimer = SONIC_INVULN_FRAMES;
    (z->body).hp = GetMaxHP(z);
    (z->body).invincibleTime = SONIC_INVULN_FRAMES;
    Sonic_PlaySfx(SONIC_SFX_RINGS_LOST);
  } else if (gSonic.rings > 0) {
    // Classic Sonic Ring Scatter + Knockback!
    Sonic_ScatterRings(z);
    AddMissionDamage(SONIC_RANK_HIT_DAMAGE);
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
    (z->body).hp = GetMaxHP(z);
    (z->body).invincibleTime = SONIC_INVULN_FRAMES;
    Sonic_PlaySfx(SONIC_SFX_RINGS_LOST);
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
  Sonic_PlaySfx(SONIC_SFX_HURT);
}
