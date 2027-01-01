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

#include "engine/actor.h"

// public functions

void setUpActor(Actor* _actor, const ActorDefinition* _definition,
                V2f32 _position, u8 _radius, void* _data) {
  _actor->position = _position;
  _actor->definition = _definition;
  _actor->data = _data;
  _actor->state = ACTOR_STATE_ACTIVE;
  _actor->radius = _radius;
}

void updateActor(Actor* _actor) {
  const ActorUpdateCallback callback = _actor->definition->updateCallback;

  if (callback != NULL && _actor->state == ACTOR_STATE_ACTIVE) {
    callback(_actor);
  }
}

void drawActor(const Actor* _actor, const Camera* _camera) {
  const ActorDrawCallback callback = _actor->definition->drawCallback;

  if (callback != NULL && _actor->state == ACTOR_STATE_ACTIVE) {
    callback(_actor, _camera);
  }
}

void tearDownActor(Actor* _actor) {
  const ActorDestroyCallback callback = _actor->definition->destroyCallback;

  if (callback != NULL) {
    callback(_actor);
  }

  _actor->state = ACTOR_STATE_DESTROYED;
  _actor->data = NULL;
}

V2f32 getActorPosition(const Actor* _actor) {
  return _actor->position;
}

f32 getActorPositionX(const Actor* _actor) {
  const V2f32 position = getActorPosition(_actor);

  return position.x;
}

f32 getActorPositionY(const Actor* _actor) {
  const V2f32 position = getActorPosition(_actor);

  return position.y;
}

void setActorPosition(Actor* _actor, V2f32 _position) {
  _actor->position = _position;
}

u8 getActorRadius(const Actor* _actor) {
  return _actor->radius;
}

bool isActorState(const Actor* _actor, ActorState _state) {
  return _actor->state == _state;
}

void setActorState(Actor* _actor, ActorState _state) {
  if (_actor->state == _state) {
    return;
  }

  _actor->state = _state;

  const ActorStateChangeCallback callback =
    _actor->definition->stateChangeCallback;

  if (callback != NULL) {
    callback(_actor);
  }
}

void* getActorData(const Actor* _actor) {
  return _actor->data;
}

V2f32 getDirectionTowardsActor(const Actor* _actor, const Actor* _target) {
  const V2f32 position1 = getActorPosition(_actor);
  const V2f32 position2 = getActorPosition(_target);
  const s32 deltaX = (s32)(position2.x - position1.x);
  const s32 deltaY = (s32)(position2.y - position1.y);
  const f32 magnitude = (f32)getApproximatedDistance(deltaX, deltaY);

  // F32_div drops the divisor's low bits, so tiny distances would divide by 0
  if (magnitude < FIX32(1)) {
    const V2f32 none = {0, 0};

    return none;
  }

  const V2f32 direction = {
    F32_div((f32)deltaX, magnitude),  // x
    F32_div((f32)deltaY, magnitude)   // y
  };

  return direction;
}

f32 getDistanceBetweenActors(const Actor* _actor1, const Actor* _actor2) {
  const V2f32 position1 = getActorPosition(_actor1);
  const V2f32 position2 = getActorPosition(_actor2);
  const s32 deltaX = (s32)(position1.x - position2.x);
  const s32 deltaY = (s32)(position1.y - position2.y);

  return (f32)getApproximatedDistance(deltaX, deltaY);
}

bool areActorsColliding(const Actor* _actor1, const Actor* _actor2) {
  const s32 radius = _actor1->radius + _actor2->radius;
  const s32 deltaX = F32_toInt(_actor1->position.x - _actor2->position.x);

  // cheap box rejection before the distance approximation
  if (abs(deltaX) > radius) {
    return FALSE;
  }

  const s32 deltaY = F32_toInt(_actor1->position.y - _actor2->position.y);

  if (abs(deltaY) > radius) {
    return FALSE;
  }

  return getApproximatedDistance(deltaX, deltaY) <= (u32)radius;
}

void collideActors(Actor* _actor1, Actor* _actor2) {
  const ActorCollisionCallback callback1 =
    _actor1->definition->collisionCallback;
  const ActorCollisionCallback callback2 =
    _actor2->definition->collisionCallback;

  if (callback1 != NULL) {
    callback1(_actor1, _actor2);
  }

  if (callback2 != NULL) {
    callback2(_actor2, _actor1);
  }
}
