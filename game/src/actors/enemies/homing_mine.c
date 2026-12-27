// MIT License
//
// Copyright (c) 2026 Devon Powell
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include <genesis.h>

#include "actor.h"
#include "actors/enemies/homing_mine.h"
#include "actors/player.h"
#include "assert.h"
#include "managed_actor.h"
#include "sprites.h"
#include "utilities.h"

// constants

#define HOMING_MINE_SPEED FIX32(1.5)
#define HOMING_MINE_SPRITE_FLAGS                                               \
  (SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |                       \
   SPR_FLAG_AUTO_TILE_UPLOAD)

// global properties

static V2s16 g_homingMineSpriteOffset;  // pixels
static u8 g_homingMineExplosionRadius;  // pixels
static u8 g_homingMineHomingRadius;     // pixels
static f32 g_homingMineSpeed;           // pixels/frame

typedef struct {
  Sprite* sprite;
  Actor* player;
} HomingMineData;

// private functions

static void update(Actor* _actor, const Stage* _stage) {
  HomingMineData* data = (HomingMineData*)getActorData(_actor);
  Actor* player = data->player;

  if (!isActorState(player, ACTOR_STATE_ACTIVE)) {
    return;
  }

  const u8 radius = getPlayerRadius(player);
  const f32 homingRadius = FIX32(g_homingMineHomingRadius + radius);
  const f32 explodeRadius = FIX32(g_homingMineExplosionRadius + radius);
  const f32 magnitude = getDistanceBetweenActors(_actor, player);

  if (magnitude <= explodeRadius) {
    setActorState(_actor, ACTOR_STATE_DESTROYED);
    doPlayerHit(player);
  } else if (magnitude <= homingRadius) {
    const V2f32 direction = getDirectionTowardsActor(_actor, player);
    V2f32 position = getActorPosition(_actor);

    position.x = position.x + F32_mul(direction.x, g_homingMineSpeed);
    position.y = position.y + F32_mul(direction.y, g_homingMineSpeed);

    setActorPosition(_actor, position);
  }
}

static void draw(const Actor* _actor, const Camera* _camera) {
  const HomingMineData* data = (const HomingMineData*)getActorData(_actor);
  Sprite* sprite = data->sprite;
  const V2f32 position = getActorPosition(_actor);
  const V2s32 cameraPosition = getCameraPositionRounded(_camera);
  const s32 offsetX = g_homingMineSpriteOffset.x + cameraPosition.x;
  const s32 offsetY = g_homingMineSpriteOffset.y + cameraPosition.y;
  const s16 positionX = F32_toRoundedInt(position.x) - offsetX;
  const s16 positionY = F32_toRoundedInt(position.y) - offsetY;

  SPR_setPosition(sprite, positionX, positionY);
}

static void stateChanged(Actor* _actor) {
  const HomingMineData* data = (const HomingMineData*)getActorData(_actor);
  const bool active = isActorState(_actor, ACTOR_STATE_ACTIVE);

  SPR_setVisibility(data->sprite, active ? AUTO_SLOW : HIDDEN);
}

static void destroy(Actor* _actor) {
  HomingMineData* data = (HomingMineData*)getActorData(_actor);

  SPR_releaseSprite(data->sprite);
  free(data);
}

// public functions

void initHomingMine() {
  const u8 spriteHalfWidth = k_mineSprite.w / 2;

  g_homingMineSpriteOffset.x = spriteHalfWidth;
  g_homingMineSpriteOffset.y = k_mineSprite.h / 2;
  g_homingMineExplosionRadius = spriteHalfWidth;
  g_homingMineHomingRadius = spriteHalfWidth * 10;
  g_homingMineSpeed = F32_div(FIX32(75), FIX32(getFrameRate()));
}

void createHomingMine(u16 _palette, V2f32 _position, Actor* _player) {
  HomingMineData* data = malloc(sizeof(HomingMineData));

  assert(data != NULL, "Failed to allocate mine homing data");

  data->player = _player;

  const s16 x = F32_toRoundedInt(_position.x) - g_homingMineSpriteOffset.x;
  const s16 y = F32_toRoundedInt(_position.y) - g_homingMineSpriteOffset.y;
  const u16 attributes = TILE_ATTR(_palette, FALSE, FALSE, FALSE);

  data->sprite = SPR_addSpriteExSafe(&k_mineSprite, x, y, attributes,
                                     HOMING_MINE_SPRITE_FLAGS);

  createManagedActor(_position, data, &update, &draw, &stateChanged, &destroy);
}
