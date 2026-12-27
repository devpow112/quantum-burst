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

#include "engine/actor.h"
#include "engine/assert.h"
#include "engine/scene.h"
#include "engine/stage.h"

// constants

#define SCENE_CULL_MARGIN (FIX32(32))  // pixels

// entity

struct _SceneActor;
typedef struct _SceneActor SceneActor;

struct _SceneActor {
  Actor actor;
  SceneActor* previous;
  SceneActor* next;
  bool culled;
  bool seen;
};

// global entities

static Stage g_sceneStage;

// global properties

static const SceneDefinition* g_sceneDefinition = NULL;
static SceneActor* g_firstSceneActor = NULL;
static SceneActor* g_lastSceneActor = NULL;
static V2f32 g_sceneScreenSize;  // pixels

// private functions

// a full screen beyond the view in any direction
static bool isFarFromView(V2f32 _position, V2f32 _view) {
  const V2f32 size = g_sceneScreenSize;

  return _position.x < _view.x - size.x || _position.x > _view.x + 2 * size.x ||
         _position.y < _view.y - size.y || _position.y > _view.y + 2 * size.y;
}

static void cullSceneActor(SceneActor* _sceneActor) {
  Actor* actor = &_sceneActor->actor;
  const ActorCullMode cullMode = actor->definition->cullMode;

  if (cullMode == ACTOR_CULL_NONE ||
      isActorState(actor, ACTOR_STATE_DESTROYED)) {
    return;
  }

  const V2f32 position = getActorPosition(actor);
  const V2f32 view = g_sceneStage.camera.position;
  const bool beforeX = position.x < view.x - SCENE_CULL_MARGIN;
  const bool afterX =
    position.x > view.x + g_sceneScreenSize.x + SCENE_CULL_MARGIN;
  const bool beforeY = position.y < view.y - SCENE_CULL_MARGIN;
  const bool afterY =
    position.y > view.y + g_sceneScreenSize.y + SCENE_CULL_MARGIN;
  const bool outside = beforeX || afterX || beforeY || afterY;

  if (cullMode == ACTOR_CULL_DESTROY) {
    if (!outside) {
      _sceneActor->seen = TRUE;
    } else if (_sceneActor->seen || isFarFromView(position, view)) {
      setActorState(actor, ACTOR_STATE_DESTROYED);
    }

    return;
  }

  const SceneEdges edges = g_sceneDefinition->destroyEdges;
  const bool destroy = ((edges & SCENE_EDGE_LEFT) && beforeX) ||
                       ((edges & SCENE_EDGE_RIGHT) && afterX) ||
                       ((edges & SCENE_EDGE_TOP) && beforeY) ||
                       ((edges & SCENE_EDGE_BOTTOM) && afterY);

  if (destroy) {
    setActorState(actor, ACTOR_STATE_DESTROYED);
  } else if (outside) {
    if (isActorState(actor, ACTOR_STATE_ACTIVE)) {
      _sceneActor->culled = TRUE;

      setActorState(actor, ACTOR_STATE_INACTIVE);
    }
  } else if (_sceneActor->culled) {
    _sceneActor->culled = FALSE;

    setActorState(actor, ACTOR_STATE_ACTIVE);
  }
}

static void updateSceneActors() {
  SceneActor* sceneActor = g_firstSceneActor;

  while (sceneActor != NULL) {
    Actor* actor = &sceneActor->actor;
    SceneActor* sceneActorNext = sceneActor->next;

    cullSceneActor(sceneActor);
    updateActor(actor);

    // removed right away so destroyed actors are never drawn
    if (isActorState(actor, ACTOR_STATE_DESTROYED)) {
      SceneActor* sceneActorPrevious = sceneActor->previous;

      tearDownActor(actor);

      if (sceneActorPrevious) {
        sceneActorPrevious->next = sceneActorNext;
      } else {
        g_firstSceneActor = sceneActorNext;
      }

      if (sceneActorNext) {
        sceneActorNext->previous = sceneActorPrevious;
      } else {
        g_lastSceneActor = sceneActorPrevious;
      }

      free(sceneActor);
    }

    sceneActor = sceneActorNext;
  }
}

static void collideSceneActors() {
  SceneActor* sceneActor = g_firstSceneActor;

  while (sceneActor != NULL) {
    Actor* actor = &sceneActor->actor;
    const ActorCategory collisionMask = actor->definition->collisionMask;
    SceneActor* other =
      collisionMask != ACTOR_CATEGORY_NONE ? g_firstSceneActor : NULL;

    while (other != NULL && isActorState(actor, ACTOR_STATE_ACTIVE)) {
      Actor* otherActor = &other->actor;

      if (otherActor != actor &&
          (otherActor->definition->category & collisionMask) &&
          isActorState(otherActor, ACTOR_STATE_ACTIVE) &&
          areActorsColliding(actor, otherActor)) {
        collideActors(actor, otherActor);
      }

      other = other->next;
    }

    sceneActor = sceneActor->next;
  }
}

static void drawSceneActors() {
  SceneActor* sceneActor = g_firstSceneActor;

  while (sceneActor != NULL) {
    drawActor(&sceneActor->actor, &g_sceneStage.camera);

    sceneActor = sceneActor->next;
  }
}

static void destroySceneActors() {
  SceneActor* sceneActor = g_firstSceneActor;

  while (sceneActor != NULL) {
    tearDownActor(&sceneActor->actor);

    SceneActor* sceneActorNext = sceneActor->next;

    free(sceneActor);

    sceneActor = sceneActorNext;
  }

  g_firstSceneActor = NULL;
  g_lastSceneActor = NULL;
}

// public functions

void initScene() {
  // SGDK resets the heap on soft reset, so any old actors are already gone
  g_sceneDefinition = NULL;
  g_firstSceneActor = NULL;
  g_lastSceneActor = NULL;
  g_sceneScreenSize.x = FIX32(VDP_getScreenWidth());
  g_sceneScreenSize.y = FIX32(VDP_getScreenHeight());
}

void loadScene(const SceneDefinition* _definition) {
  const u16 spritePaletteIndex = _definition->spritePaletteIndex;

  g_sceneDefinition = _definition;

  PAL_setPalette(spritePaletteIndex, _definition->spritePalette->data, DMA);
  setUpStage(&g_sceneStage, &_definition->stage,
             _definition->cameraPositionCallback);

  if (_definition->setUpCallback != NULL) {
    _definition->setUpCallback();
  }

  const SceneActorDefinition* actor = _definition->actors;
  u16 count = _definition->actorCount;

  while (count--) {
    const V2f32 position = {
      FIX32(actor->position.x),  // x
      FIX32(actor->position.y)   // y
    };

    actor->create(spritePaletteIndex, position);
    actor++;
  }

  updateStage(&g_sceneStage);
}

void updateScene() {
  if (g_sceneDefinition->updateCallback != NULL) {
    g_sceneDefinition->updateCallback();
  }

  updateSceneActors();
  collideSceneActors();
  updateStage(&g_sceneStage);
}

void drawScene() {
  drawStage(&g_sceneStage);
  drawSceneActors();
}

void unloadScene() {
  destroySceneActors();
  tearDownStage(&g_sceneStage);

  g_sceneDefinition = NULL;
}

Actor* createSceneActor(const ActorDefinition* _definition, V2f32 _position,
                        u8 _radius, void* _data) {
  SceneActor* sceneActor = malloc(sizeof(SceneActor));

  assert(sceneActor != NULL, "Failed to allocate scene actor");

  Actor* actor = &sceneActor->actor;

  setUpActor(actor, _definition, _position, _radius, _data);

  sceneActor->next = NULL;
  sceneActor->culled = FALSE;
  sceneActor->seen = FALSE;

  if (g_firstSceneActor == NULL) {
    sceneActor->previous = NULL;
    g_firstSceneActor = sceneActor;
    g_lastSceneActor = sceneActor;
  } else {
    sceneActor->previous = g_lastSceneActor;
    g_lastSceneActor->next = sceneActor;
    g_lastSceneActor = sceneActor;
  }

  return actor;
}

const Stage* getSceneStage() {
  return &g_sceneStage;
}
