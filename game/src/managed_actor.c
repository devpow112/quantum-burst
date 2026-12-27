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
#include "assert.h"
#include "managed_actor.h"

// constants

#define MANAGED_ACTOR_CULL_MARGIN (FIX32(32))  // pixels

// entity

struct _ManagedActor;
typedef struct _ManagedActor ManagedActor;

struct _ManagedActor {
  Actor actor;
  ManagedActor* previous;
  ManagedActor* next;
};

// global properties

static ManagedActor* g_firstManagedActor = NULL;
static ManagedActor* g_lastManagedActor = NULL;

// private functions

static void cullManagedActor(Actor* _actor, const Stage* _stage) {
  if (isActorState(_actor, ACTOR_STATE_DESTROYED)) {
    return;
  }

  const f32 positionX = getActorPositionX(_actor);

  if (positionX < _stage->minimumX - MANAGED_ACTOR_CULL_MARGIN) {
    setActorState(_actor, ACTOR_STATE_DESTROYED);
  } else if (positionX > _stage->maximumX + MANAGED_ACTOR_CULL_MARGIN) {
    setActorState(_actor, ACTOR_STATE_INACTIVE);
  } else if (isActorState(_actor, ACTOR_STATE_INACTIVE)) {
    setActorState(_actor, ACTOR_STATE_ACTIVE);
  }
}

// public functions

void initManagedActors() {
  g_firstManagedActor = NULL;
  g_lastManagedActor = NULL;
}

void createManagedActor(V2f32 _position, void* _data,
                        ActorUpdateCallback _updateCallback,
                        ActorDrawCallback _drawCallback,
                        ActorStateCallback _stateCallback,
                        ActorDestroyCallback _destroyCallback) {
  ManagedActor* managedActor = malloc(sizeof(ManagedActor));

  assert(managedActor != NULL, "Failed to allocate managed actor");

  Actor* actor = &managedActor->actor;

  setUpActor(actor, _position, _data, _updateCallback, _drawCallback,
             _stateCallback, _destroyCallback);

  managedActor->next = NULL;

  if (g_firstManagedActor == NULL) {
    managedActor->previous = NULL;
    g_firstManagedActor = managedActor;
    g_lastManagedActor = managedActor;
  } else if (g_lastManagedActor != NULL) {
    managedActor->previous = g_lastManagedActor;
    g_lastManagedActor->next = managedActor;
    g_lastManagedActor = managedActor;
  }
}

void updateManagedActors(const Stage* _stage) {
  if (_stage == NULL) {
    return;
  }

  ManagedActor* managedActor = g_firstManagedActor;

  while (managedActor != NULL) {
    Actor* actor = &managedActor->actor;
    ManagedActor* managedActorNext = managedActor->next;

    cullManagedActor(actor, _stage);
    updateActor(actor, _stage);

    // removed right away so destroyed actors are never drawn
    if (isActorState(actor, ACTOR_STATE_DESTROYED)) {
      ManagedActor* managedActorPrevious = managedActor->previous;

      tearDownActor(actor);

      if (managedActorPrevious) {
        managedActorPrevious->next = managedActorNext;
      } else {
        g_firstManagedActor = managedActorNext;
      }

      if (managedActorNext) {
        managedActorNext->previous = managedActorPrevious;
      } else {
        g_lastManagedActor = managedActorPrevious;
      }

      free(managedActor);
    }

    managedActor = managedActorNext;
  }
}

void drawManagedActors(const Camera* _camera) {
  if (_camera == NULL) {
    return;
  }

  ManagedActor* managedActor = g_firstManagedActor;

  while (managedActor != NULL) {
    drawActor(&managedActor->actor, _camera);

    managedActor = managedActor->next;
  }
}

void destroyManagedActors() {
  ManagedActor* managedActor = g_firstManagedActor;

  while (managedActor != NULL) {
    tearDownActor(&managedActor->actor);

    ManagedActor* managedActorNext = managedActor->next;

    free(managedActor);

    managedActor = managedActorNext;
  }

  g_firstManagedActor = NULL;
  g_lastManagedActor = NULL;
}
