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

#include "actors/player.h"
#include "engine/actor.h"
#include "engine/scene.h"
#include "game.h"
#include "scenes/scene_1.h"

// global properties

static bool g_paused;

// private functions

static void joyHandlerGamePlay(u16 _joy, u16 _changed, u16 _state) {
  if (_state & _changed & BUTTON_START) {
    g_paused = !g_paused;

    if (g_paused) {
      return;  // don't process any more input events
    }
  }
}

static void setUpGamePlay() {
  JOY_setEventHandler(&joyHandlerGamePlay);
  VDP_resetScreen();
  loadScene(&k_scene1);

#ifdef DEBUG
  PAL_setColor(PAL3 * 16 + 15, RGB24_TO_VDPCOLOR(0xFFFF00));
  VDP_setTextPalette(PAL3);
#endif

  g_paused = FALSE;
}

static void updateGamePlay() {
  SPR_update();

#ifdef DEBUG
  VDP_showFPS(FALSE, 1, 1);
  VDP_showCPULoad(1, 2);
#endif

  SYS_doVBlankProcess();
}

static void tearDownGamePlay() {
  JOY_setEventHandler(NULL);
  unloadScene();
  updateGamePlay();

#ifdef DEBUG
  VDP_setTextPalette(PAL0);
#endif
}

// public functions

void processGamePlay() {
  setUpGamePlay();

  while (isGameState(STATE_PLAY)) {
    if (!g_paused) {
      updateScene();

      if (!isActorState(getPlayer(), ACTOR_STATE_ACTIVE)) {
        setGameState(STATE_CREDITS);
      }
    }

    drawScene();
    updateGamePlay();
  }

  tearDownGamePlay();
}
