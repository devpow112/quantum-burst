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

#ifndef __QUANTUM_BURST_ENGINE_SCENE_H__
#define __QUANTUM_BURST_ENGINE_SCENE_H__

#include <genesis.h>

#include "engine/actor.h"
#include "engine/camera.h"
#include "engine/stage.h"

// entity

typedef void (*SceneCallback)();
typedef void (*SceneActorCreateCallback)(u16 _palette, V2f32 _position);

typedef struct {
  SceneActorCreateCallback create;
  V2s16 position;  // pixels
} SceneActorDefinition;

typedef struct {
  StageDefinition stage;
  const Palette* spritePalette;
  u16 spritePaletteIndex;
  const SceneActorDefinition* actors;
  u16 actorCount;
  CameraPositionCallback cameraPositionCallback;
  SceneCallback setUpCallback;   // after the stage, before actors spawn
  SceneCallback updateCallback;  // before actors update
} SceneDefinition;

// life-cycle

void initScene();

void loadScene(const SceneDefinition* _definition);

void updateScene();

void drawScene();

void unloadScene();

// actors

Actor* createSceneActor(V2f32 _position, void* _data,
                        ActorUpdateCallback _updateCallback,
                        ActorDrawCallback _drawCallback,
                        ActorStateCallback _stateCallback,
                        ActorDestroyCallback _destroyCallback);

// properties

const Stage* getSceneStage();

#endif  // __QUANTUM_BURST_ENGINE_SCENE_H__
