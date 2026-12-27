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

#include "actors/categories.h"
#include "actors/player.h"
#include "auto_scroll.h"
#include "engine/actor.h"
#include "engine/assert.h"
#include "engine/camera.h"
#include "engine/scene.h"
#include "sprites.h"
#include "utilities.h"

// constants

#define PLAYER_SCREEN_BUFFER 2                         // pixels
#define PLAYER_ATTACK_COOLDOWN_DEFAULT 0               // seconds
#define PLAYER_ATTACK_COOLDOWN_DURATION (FIX16(0.05))  // seconds
#define PLAYER_DAMAGE_COOLDOWN_DEFAULT 0               // seconds
#define PLAYER_DAMAGE_COOLDOWN_DURATION (FIX16(1))     // seconds
#define PLAYER_BANKING_DIRECTION_DEFAULT 0
#define PLAYER_BANKING_DIRECTION_MAX_DOWN (FIX16(2))
#define PLAYER_BANKING_DIRECTION_MAX_UP (-PLAYER_BANKING_DIRECTION_MAX_DOWN)
#define PLAYER_HEALTH_DEFAULT 2
#define PLAYER_SPRITE_FLAGS                                                    \
  (SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |                       \
   SPR_FLAG_AUTO_TILE_UPLOAD)

// global entities

static Actor* g_player = NULL;

// global properties

static V2f32 g_playerBuffer;        // pixels
static V2s16 g_playerSpriteOffset;  // pixels
static f32 g_playerVelocity;        // pixels/frame
static f16 g_playerBankingRate;     // fps
static f16 g_playerFrameDeltaTime;  // seconds

typedef struct {
  Sprite* sprite;
  f16 bankDirection;
  f16 attackCooldown;
  f16 damageCooldown;
  u8 health;
} PlayerData;

// private functions

static void processMovement(Actor* _actor, PlayerData* _data) {
  V2f32 position = getActorPosition(_actor);
  const f32 previousPositionY = position.y;
  const u16 inputState = JOY_readJoypad(JOY_1);
  f16 bankDirection = _data->bankDirection;

  position.x = position.x + getAutoScrollSpeed();

  if (inputState & BUTTON_LEFT) {
    position.x = position.x - g_playerVelocity;
  }

  if (inputState & BUTTON_RIGHT) {
    position.x = position.x + g_playerVelocity;
  }

  if (inputState & BUTTON_UP) {
    position.y = position.y - g_playerVelocity;
  }

  if (inputState & BUTTON_DOWN) {
    position.y = position.y + g_playerVelocity;
  }

  const f32 minimumX = getAutoScrollMinimumX() + g_playerBuffer.x;
  const f32 maximumX = getAutoScrollMaximumX() - g_playerBuffer.x;
  const f32 minimumY = g_playerBuffer.y;
  const f32 maximumY = FIX32(getSceneStage()->height) - g_playerBuffer.y;

  position.x = clamp(position.x, minimumX, maximumX);
  position.y = clamp(position.y, minimumY, maximumY);

  const s8 deltaY = F32_toRoundedInt(previousPositionY - position.y);

  if (deltaY == 0) {
    if (bankDirection < PLAYER_BANKING_DIRECTION_DEFAULT) {
      bankDirection = bankDirection + g_playerBankingRate;
    } else if (bankDirection > PLAYER_BANKING_DIRECTION_DEFAULT) {
      bankDirection = bankDirection - g_playerBankingRate;
    }
  } else if (deltaY > 0 && bankDirection > PLAYER_BANKING_DIRECTION_MAX_UP) {
    bankDirection = bankDirection - g_playerBankingRate;
  } else if (deltaY < 0 && bankDirection < PLAYER_BANKING_DIRECTION_MAX_DOWN) {
    bankDirection = bankDirection + g_playerBankingRate;
  }

  _data->bankDirection = clamp(bankDirection, PLAYER_BANKING_DIRECTION_MAX_UP,
                               PLAYER_BANKING_DIRECTION_MAX_DOWN);

  setActorPosition(_actor, position);
}

static void processAttack(PlayerData* _data) {
  const u16 inputState = JOY_readJoypad(JOY_1);
  f16 attackCooldown = _data->attackCooldown;

  if (attackCooldown > 0) {
    attackCooldown = attackCooldown - g_playerFrameDeltaTime;
  } else if ((inputState & BUTTON_A)) {
    attackCooldown = PLAYER_ATTACK_COOLDOWN_DURATION;
  }

  _data->attackCooldown = attackCooldown;
}

static void processDamage(PlayerData* _data) {
  f16 damageCooldown = _data->damageCooldown;

  if (damageCooldown > 0) {
    damageCooldown = damageCooldown - g_playerFrameDeltaTime;
  }

  _data->damageCooldown = damageCooldown;
}

static void update(Actor* _actor) {
  PlayerData* data = (PlayerData*)getActorData(_actor);

  processMovement(_actor, data);
  processAttack(data);
  processDamage(data);
}

static void draw(const Actor* _actor, const Camera* _camera) {
  const V2f32 position = getActorPosition(_actor);
  const V2s32 cameraPosition = getCameraPositionRounded(_camera);
  const s32 offsetX = g_playerSpriteOffset.x + cameraPosition.x;
  const s32 offsetY = g_playerSpriteOffset.y + cameraPosition.y;
  const s16 positionX = F32_toRoundedInt(position.x) - offsetX;
  const s16 positionY = F32_toRoundedInt(position.y) - offsetY;
  const PlayerData* data = (const PlayerData*)getActorData(_actor);
  const f16 bankDirection = data->bankDirection;
  const f16 bankMagnitude = abs(bankDirection);
  Sprite* sprite = data->sprite;
  SpriteVisibility visibility;

  if (data->damageCooldown > 0) {
    visibility = SPR_isVisible(sprite, FALSE) ? HIDDEN : AUTO_SLOW;
  } else {
    visibility = AUTO_SLOW;
  }

  SPR_setVisibility(sprite, visibility);

  if (visibility == HIDDEN) {
    return;
  }

  SPR_setPosition(sprite, positionX, positionY);
  SPR_setVFlip(sprite, bankDirection > 0);

  if (bankMagnitude >= FIX16(2)) {
    SPR_setAnimAndFrame(sprite, 1, 1);
  } else if (bankMagnitude >= FIX16(1)) {
    SPR_setAnimAndFrame(sprite, 1, 0);
  } else {
    SPR_setAnim(sprite, 0);
  }
}

static void destroy(Actor* _actor) {
  PlayerData* data = (PlayerData*)getActorData(_actor);

  SPR_releaseSprite(data->sprite);
  free(data);

  g_player = NULL;
}

static void collide(Actor* _actor, Actor* _other) {
  PlayerData* data = (PlayerData*)getActorData(_actor);

  if (data->damageCooldown > PLAYER_DAMAGE_COOLDOWN_DEFAULT) {
    return;
  }

  data->damageCooldown = PLAYER_DAMAGE_COOLDOWN_DURATION;
  data->health--;

  if (data->health == 0) {
    setActorState(_actor, ACTOR_STATE_INACTIVE);
  }
}

// constants

static const ActorDefinition k_playerDefinition = {
  .updateCallback = &update,
  .drawCallback = &draw,
  .collisionCallback = &collide,
  .destroyCallback = &destroy,
  .cullMode = ACTOR_CULL_NONE,
  .category = ACTOR_CATEGORY_PLAYER,
  .collisionMask = ACTOR_CATEGORY_ENEMY,
};

// public functions

void initPlayer() {
  const V2s16 spriteOffset = {
    k_shipSprite.w / 2,  // x
    k_shipSprite.h / 2   // y
  };
  const V2f32 buffer = {
    FIX32(PLAYER_SCREEN_BUFFER + spriteOffset.x),  // x
    FIX32(PLAYER_SCREEN_BUFFER + spriteOffset.y),  // y
  };
  const u8 fps = getFrameRate();

  g_playerSpriteOffset = spriteOffset;
  g_playerBuffer = buffer;
  g_playerVelocity = F32_div(FIX32(120), FIX32(fps));
  g_playerBankingRate = F16_div(FIX16(20), FIX16(fps));
  g_playerFrameDeltaTime = F32_toFix16(getFrameDeltaTime());
  g_player = NULL;  // the heap is reset on soft reset
}

void createPlayer(u16 _paletteIndex, V2f32 _position) {
  PlayerData* data = malloc(sizeof(PlayerData));

  assert(data != NULL, "Failed to allocate player data");

  data->bankDirection = PLAYER_BANKING_DIRECTION_DEFAULT;
  data->attackCooldown = PLAYER_ATTACK_COOLDOWN_DEFAULT;
  data->damageCooldown = PLAYER_DAMAGE_COOLDOWN_DEFAULT;
  data->health = PLAYER_HEALTH_DEFAULT;

  const s16 x = F32_toRoundedInt(_position.x) - g_playerSpriteOffset.x;
  const s16 y = F32_toRoundedInt(_position.y) - g_playerSpriteOffset.y;
  const u16 attributes = TILE_ATTR(_paletteIndex, TRUE, FALSE, FALSE);

  data->sprite =
    SPR_addSpriteExSafe(&k_shipSprite, x, y, attributes, PLAYER_SPRITE_FLAGS);

  g_player =
    createSceneActor(&k_playerDefinition, _position, k_shipSprite.w / 2, data);
}

Actor* getPlayer() {
  return g_player;
}
