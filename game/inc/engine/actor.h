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

#ifndef __QUANTUM_BURST_ENGINE_ACTOR_H__
#define __QUANTUM_BURST_ENGINE_ACTOR_H__

#include <genesis.h>

#include "engine/camera.h"

// constants

#define ACTOR_CATEGORY_NONE 0

// entity

typedef u16 ActorCategory;  // bit flags defined by the game

typedef enum {
  ACTOR_STATE_ACTIVE,
  ACTOR_STATE_INACTIVE,
  ACTOR_STATE_DESTROYED
} ActorState;

typedef enum {
  ACTOR_CULL_NONE,        // never culled
  ACTOR_CULL_DEACTIVATE,  // inactive off screen, destroyed past destroy edges
  ACTOR_CULL_DESTROY,     // destroyed once it has been on screen and leaves
} ActorCullMode;

struct _Actor;
typedef struct _Actor Actor;

typedef void (*ActorUpdateCallback)(Actor* _actor);
typedef void (*ActorDrawCallback)(const Actor* _actor, const Camera* _camera);
typedef void (*ActorStateChangeCallback)(Actor* _actor);
typedef void (*ActorCollisionCallback)(Actor* _actor, Actor* _other);
typedef void (*ActorDestroyCallback)(Actor* _actor);

// shared by every actor of a type so it can live in ROM
typedef struct {
  ActorUpdateCallback updateCallback;
  ActorDrawCallback drawCallback;
  ActorStateChangeCallback stateChangeCallback;
  ActorCollisionCallback collisionCallback;
  ActorDestroyCallback destroyCallback;
  ActorCullMode cullMode;
  ActorCategory category;
  ActorCategory collisionMask;  // set on one side of a pair, both are notified
} ActorDefinition;

struct _Actor {
  V2f32 position;
  const ActorDefinition* definition;
  void* data;
  ActorState state;
  u8 radius;  // pixels
};

// life-cycle

void setUpActor(Actor* _actor, const ActorDefinition* _definition,
                V2f32 _position, u8 _radius, void* _data);

void updateActor(Actor* _actor);

void drawActor(const Actor* _actor, const Camera* _camera);

void tearDownActor(Actor* _actor);

// properties

V2f32 getActorPosition(const Actor* _actor);

f32 getActorPositionX(const Actor* _actor);

f32 getActorPositionY(const Actor* _actor);

void setActorPosition(Actor* _actor, V2f32 _position);

u8 getActorRadius(const Actor* _actor);

bool isActorState(const Actor* _actor, ActorState _state);

void setActorState(Actor* _actor, ActorState _state);

void* getActorData(const Actor* _actor);

// utilities

V2f32 getDirectionTowardsActor(const Actor* _actor, const Actor* _target);

f32 getDistanceBetweenActors(const Actor* _actor1, const Actor* _actor2);

bool areActorsColliding(const Actor* _actor1, const Actor* _actor2);

void collideActors(Actor* _actor1, Actor* _actor2);

#endif  // __QUANTUM_BURST_ENGINE_ACTOR_H__
