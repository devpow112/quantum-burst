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

#include "camera.h"
#include "maps.h"
#include "stage.h"
#include "utilities.h"

// global properties

static f32 g_stageScreenWidth;  // pixels

// public functions

void initStage() {
  g_stageScreenWidth = FIX32(VDP_getScreenWidth());
}

void setUpStage(Stage* _stage, u16 _palette) {
  VDP_loadTileSet(&k_stage1TileSet, TILE_USER_INDEX, DMA);

  const u16 attributes =
    TILE_ATTR_FULL(_palette, FALSE, FALSE, FALSE, TILE_USER_INDEX);

  _stage->map = MAP_create(&k_stage1Map, BG_B, attributes);

  const f32 fps = FIX32(getFrameRate());

  _stage->width = k_stage1Map.w * 128;
  _stage->height = k_stage1Map.h * 128;
  _stage->minimumX = 0;
  _stage->maximumX = _stage->minimumX + g_stageScreenWidth;
  _stage->speed = F32_div(FIX32(120), fps);

  const V2f32 position = {
    0,                         // x
    FIX32(_stage->height / 2)  // y
  };

  _stage->startPosition = position;
}

void updateStage(Stage* _stage) {
  const f32 width = FIX32(_stage->width);
  const f32 speed = _stage->speed;
  const f32 minimumX = _stage->minimumX + speed;
  const f32 maximumX = _stage->maximumX + speed;

  _stage->minimumX = clamp(minimumX, 0, width - g_stageScreenWidth);
  _stage->maximumX = clamp(maximumX, g_stageScreenWidth, width);
}

void drawStage(const Stage* _stage, const Camera* _camera) {
  const V2s32 position = getCameraPositionRounded(_camera);

  MAP_scrollTo(_stage->map, position.x, position.y);
}

void tearDownStage(Stage* _stage) {
  MAP_release(_stage->map);
}
