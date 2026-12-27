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

#include "actors/enemies/homing_mine.h"
#include "actors/enemies/mine.h"
#include "actors/player.h"
#include "auto_scroll.h"
#include "engine/actor.h"
#include "engine/scene.h"
#include "maps.h"
#include "scenes/scene_1.h"
#include "sprites.h"

// constants

#define SCENE_1_SCROLL_SPEED 120  // pixels/second

// private functions

static void setUp() {
  setUpAutoScroll(SCENE_1_SCROLL_SPEED, getSceneStage()->width);
}

static V2f32 cameraPositionCallback() {
  const V2f32 position = {
    F32_avg(getAutoScrollMinimumX(), getAutoScrollMaximumX()),  // x
    getActorPositionY(getPlayer())                              // y
  };

  return position;
}

// definition

static const SceneActorDefinition k_scene1Actors[] = {
  {&createPlayer, {0, 192}},
  {&createMine, {200, 92}},
  {&createHomingMine, {400, 292}},
  {&createHomingMine, {600, 92}},
};

const SceneDefinition k_scene1 = {
  .stage =
    {
      .palette = &k_map1Palette,
      .tileSet = &k_map1TileSet,
      .map = &k_map1Map,
      .paletteIndex = PAL1,
    },
  .spritePalette = &k_primarySpritePalette,
  .spritePaletteIndex = PAL2,
  .actors = k_scene1Actors,
  .actorCount = sizeof(k_scene1Actors) / sizeof(k_scene1Actors[0]),
  .destroyEdges = SCENE_EDGE_LEFT,
  .cameraPositionCallback = &cameraPositionCallback,
  .setUpCallback = &setUp,
  .updateCallback = &updateAutoScroll,
};
