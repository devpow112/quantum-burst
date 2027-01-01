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

#include "auto_scroll.h"
#include "utilities.h"

// global properties

static f32 g_autoScrollScreenWidth;  // pixels
static f32 g_autoScrollWidth;        // pixels
static f32 g_autoScrollSpeed;        // pixels/frame
static f32 g_autoScrollMinimumX;     // pixels
static f32 g_autoScrollMaximumX;     // pixels

// public functions

void initAutoScroll() {
  g_autoScrollScreenWidth = FIX32(VDP_getScreenWidth());
}

void setUpAutoScroll(u16 _speed, u32 _width) {
  g_autoScrollWidth = FIX32(_width);
  g_autoScrollSpeed = F32_div(FIX32(_speed), FIX32(getFrameRate()));
  g_autoScrollMinimumX = 0;
  g_autoScrollMaximumX = g_autoScrollScreenWidth;
}

void updateAutoScroll() {
  const f32 minimumX = g_autoScrollMinimumX + g_autoScrollSpeed;
  const f32 maximumX = g_autoScrollMaximumX + g_autoScrollSpeed;

  g_autoScrollMinimumX =
    clamp(minimumX, 0, g_autoScrollWidth - g_autoScrollScreenWidth);
  g_autoScrollMaximumX =
    clamp(maximumX, g_autoScrollScreenWidth, g_autoScrollWidth);
}

f32 getAutoScrollSpeed() {
  return g_autoScrollSpeed;
}

f32 getAutoScrollMinimumX() {
  return g_autoScrollMinimumX;
}

f32 getAutoScrollMaximumX() {
  return g_autoScrollMaximumX;
}
