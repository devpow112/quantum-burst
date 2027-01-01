// MIT License
//
// Copyright (c) 2027 Devon Powell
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

#include "actors/categories.h"
#include "actors/enemies/homing_mine.h"
#include "actors/player.h"
#include "engine/actor.h"
#include "engine/assert.h"
#include "engine/scene.h"
#include "sprites.h"
#include "utilities.h"

// constants

#define HOMING_MINE_SPEED FIX32(1.5)
#define HOMING_MINE_SPRITE_FLAGS                                               \
  (SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |                       \
   SPR_FLAG_AUTO_TILE_UPLOAD)

// global properties

static V2s16 g_homingMineSpriteOffset;  // pixels
static u8 g_homingMineRadius;           // pixels
static u8 g_homingMineHomingRadius;     // pixels
static f32 g_homingMineSpeed;           // pixels/frame

typedef struct {
  Sprite* sprite;
} HomingMineData;

// private functions

static void update(Actor* _actor) {
  Actor* player = getPlayer();

  if (!isActorState(player, ACTOR_STATE_ACTIVE)) {
    return;
  }

  const u8 radius = getActorRadius(player);
  const f32 homingRadius = FIX32(g_homingMineHomingRadius + radius);

  if (getDistanceBetweenActors(_actor, player) > homingRadius) {
    return;
  }

  const V2f32 direction = getDirectionTowardsActor(_actor, player);
  V2f32 position = getActorPosition(_actor);

  position.x = position.x + F32_mul(direction.x, g_homingMineSpeed);
  position.y = position.y + F32_mul(direction.y, g_homingMineSpeed);

  setActorPosition(_actor, position);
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

static void collide(Actor* _actor, Actor* _other) {
  setActorState(_actor, ACTOR_STATE_DESTROYED);
}

static void destroy(Actor* _actor) {
  HomingMineData* data = (HomingMineData*)getActorData(_actor);

  SPR_releaseSprite(data->sprite);
  free(data);
}

// constants

static const ActorDefinition k_homingMineDefinition = {
  .updateCallback = &update,
  .drawCallback = &draw,
  .stateChangeCallback = &stateChanged,
  .collisionCallback = &collide,
  .destroyCallback = &destroy,
  .cullMode = ACTOR_CULL_DEACTIVATE,
  .category = ACTOR_CATEGORY_ENEMY,
};

// public functions

void initHomingMine() {
  const u8 spriteHalfWidth = k_mineSprite.w / 2;

  g_homingMineSpriteOffset.x = spriteHalfWidth;
  g_homingMineSpriteOffset.y = k_mineSprite.h / 2;
  g_homingMineRadius = spriteHalfWidth;
  g_homingMineHomingRadius = spriteHalfWidth * 10;
  g_homingMineSpeed = F32_div(FIX32(75), FIX32(getFrameRate()));
}

void createHomingMine(u16 _paletteIndex, V2f32 _position) {
  HomingMineData* data = malloc(sizeof(HomingMineData));

  assert(data != NULL, "Failed to allocate mine homing data");

  const s16 x = F32_toRoundedInt(_position.x) - g_homingMineSpriteOffset.x;
  const s16 y = F32_toRoundedInt(_position.y) - g_homingMineSpriteOffset.y;
  const u16 attributes = TILE_ATTR(_paletteIndex, FALSE, FALSE, FALSE);

  data->sprite = SPR_addSpriteExSafe(&k_mineSprite, x, y, attributes,
                                     HOMING_MINE_SPRITE_FLAGS);

  createSceneActor(&k_homingMineDefinition, _position, g_homingMineRadius,
                   data);
}
