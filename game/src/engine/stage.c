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

#include "engine/camera.h"
#include "engine/stage.h"

// global properties

static V2f32 g_stageScreenSize;  // pixels

// public functions

void initStage() {
  g_stageScreenSize.x = FIX32(VDP_getScreenWidth());
  g_stageScreenSize.y = FIX32(VDP_getScreenHeight());
}

void setUpStage(Stage* _stage, const StageDefinition* _definition,
                CameraPositionCallback _cameraPositionCallback) {
  const MapDefinition* map = _definition->map;
  const u16 paletteIndex = _definition->paletteIndex;
  const u16 attributes =
    TILE_ATTR_FULL(paletteIndex, FALSE, FALSE, FALSE, TILE_USER_INDEX);

  PAL_setPalette(paletteIndex, _definition->palette->data, DMA);
  VDP_loadTileSet(_definition->tileSet, TILE_USER_INDEX, DMA);

  _stage->map = MAP_create(map, BG_B, attributes);
  _stage->width = map->w * 128;
  _stage->height = map->h * 128;

  setUpCamera(&_stage->camera, _cameraPositionCallback, FALSE);
}

void updateStage(Stage* _stage) {
  Camera* camera = &_stage->camera;

  updateCamera(camera);

  // keep the view inside the map
  const f32 maximumX = FIX32(_stage->width) - g_stageScreenSize.x;
  const f32 maximumY = FIX32(_stage->height) - g_stageScreenSize.y;

  camera->position.x = clamp(camera->position.x, 0, maximumX);
  camera->position.y = clamp(camera->position.y, 0, maximumY);
}

void drawStage(const Stage* _stage) {
  const V2s32 position = getCameraPositionRounded(&_stage->camera);

  MAP_scrollTo(_stage->map, position.x, position.y);
}

void tearDownStage(Stage* _stage) {
  tearDownCamera(&_stage->camera);
  MAP_release(_stage->map);
}
