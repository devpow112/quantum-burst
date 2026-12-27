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

#ifndef __QUANTUM_BURST_ENGINE_STAGE_H__
#define __QUANTUM_BURST_ENGINE_STAGE_H__

#include <genesis.h>

#include "engine/camera.h"

// entity

typedef struct {
  const Palette* palette;
  const TileSet* tileSet;
  const MapDefinition* map;
  u16 paletteIndex;
} StageDefinition;

typedef struct {
  Map* map;
  Camera camera;
  u32 width;   // pixels
  u32 height;  // pixels
} Stage;

// life-cycle

void initStage();

void setUpStage(Stage* _stage, const StageDefinition* _definition,
                CameraPositionCallback _cameraPositionCallback);

void updateStage(Stage* _stage);

void drawStage(const Stage* _stage);

void tearDownStage(Stage* _stage);

#endif  // __QUANTUM_BURST_ENGINE_STAGE_H__
