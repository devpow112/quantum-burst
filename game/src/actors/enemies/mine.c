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
#include "actors/enemies/mine.h"
#include "actors/player.h"
#include "assert.h"
#include "managed_actor.h"
#include "sprites.h"

// constants
#define MINE_SPRITE_FLAGS                                                      \
  (SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |                       \
   SPR_FLAG_AUTO_TILE_UPLOAD)

// global properties

static V2s16 g_mineSpriteOffset;  // pixels
static u8 g_mineExplosionRadius;  // pixels

typedef struct {
  Sprite* sprite;
  Actor* player;
} MineData;

// private functions

static void update(Actor* _actor, const Stage* _stage) {
  MineData* data = (MineData*)getActorData(_actor);
  Actor* player = data->player;

  if (!isActorState(player, ACTOR_STATE_ACTIVE)) {
    return;
  }

  const u8 radius = getPlayerRadius(player);
  const f32 explodeRadius = FIX32(g_mineExplosionRadius + radius);
  const f32 magnitude = getDistanceBetweenActors(_actor, player);

  if (magnitude <= explodeRadius) {
    setActorState(_actor, ACTOR_STATE_DESTROYED);
    doPlayerHit(player);
  }
}

static void draw(const Actor* _actor, const Camera* _camera) {
  const MineData* data = (const MineData*)getActorData(_actor);
  Sprite* sprite = data->sprite;
  const V2f32 position = getActorPosition(_actor);
  const V2s32 cameraPosition = getCameraPositionRounded(_camera);
  const s32 offsetX = g_mineSpriteOffset.x + cameraPosition.x;
  const s32 offsetY = g_mineSpriteOffset.y + cameraPosition.y;
  const s16 positionX = F32_toRoundedInt(position.x) - offsetX;
  const s16 positionY = F32_toRoundedInt(position.y) - offsetY;

  SPR_setPosition(sprite, positionX, positionY);
}

static void stateChanged(Actor* _actor) {
  const MineData* data = (const MineData*)getActorData(_actor);
  const bool active = isActorState(_actor, ACTOR_STATE_ACTIVE);

  SPR_setVisibility(data->sprite, active ? AUTO_SLOW : HIDDEN);
}

static void destroy(Actor* _actor) {
  MineData* data = (MineData*)getActorData(_actor);

  SPR_releaseSprite(data->sprite);
  free(data);
}

// public functions

void initMine() {
  const u8 spriteHalfWidth = k_mineSprite.w / 2;

  g_mineSpriteOffset.x = spriteHalfWidth;
  g_mineSpriteOffset.y = k_mineSprite.h / 2;
  g_mineExplosionRadius = spriteHalfWidth;
}

void createMine(u16 _palette, V2f32 _position, Actor* _player) {
  MineData* data = malloc(sizeof(MineData));

  assert(data != NULL, "Failed to allocate mine data");

  data->player = _player;

  const s16 x = F32_toRoundedInt(_position.x) - g_mineSpriteOffset.x;
  const s16 y = F32_toRoundedInt(_position.y) - g_mineSpriteOffset.y;
  const u16 attributes = TILE_ATTR(_palette, FALSE, FALSE, FALSE);

  data->sprite =
    SPR_addSpriteExSafe(&k_mineSprite, x, y, attributes, MINE_SPRITE_FLAGS);

  createManagedActor(_position, data, &update, &draw, &stateChanged, &destroy);
}
