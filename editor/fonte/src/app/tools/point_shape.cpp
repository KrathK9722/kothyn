// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite
// Copyright (C) 2001-2015  David Capello
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/tools/point_shape.h"

#include "app/tools/ink.h"
#include "app/tools/tool_loop.h"
#include "app/util/wrap_value.h"
#include "doc/brush.h"
#include "doc/image.h"
#include "doc/layer.h"
#include "doc/sprite.h"

namespace app {
namespace tools {

using namespace doc;
using namespace filters;

int dither_level = 0;
bool dither_two = true;

// The secondary color fills the holes only with inks that really paint a color.
static bool dither_fills(ToolLoop* loop)
{
  Ink* ink = loop->getInk();
  if (!dither_two || !ink->isPaint() || ink->isEraser() || ink->isShading() || ink->isEffect() ||
      loop->getBrush()->type() == kImageBrushType)
    return false;
  color_t c = loop->getSecondaryColor();
  switch (loop->sprite()->pixelFormat()) {
    case IMAGE_RGB: return rgba_geta(c) > 0;
    case IMAGE_GRAYSCALE: return graya_geta(c) > 0;
    case IMAGE_INDEXED: return loop->getLayer()->isBackground() || c != loop->sprite()->transparentColor();
  }
  return false;
}

// Paints only some pixels of the line, following an ordered 4x4 pattern
// fixed to the sprite.
static void dither_hline(int x1, int y, int x2, ToolLoop* loop)
{
  if (dither_level <= 0 || dither_level >= 16) {
    loop->getInk()->inkHline(x1, y, x2, loop);
    return;
  }
  static const int bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
  gfx::Point o = (loop->getInk()->needsCelCoordinates() ? loop->getCelOrigin(): gfx::Point(0, 0));
  const bool fills = dither_fills(loop);
  const color_t first = loop->getPrimaryColor();
  for (int x=x1; x<=x2; ++x) {
    if (bayer[(y+o.y) & 3][(x+o.x) & 3] < dither_level)
      loop->getInk()->inkHline(x, y, x, loop);
    else if (fills) {
      loop->setPrimaryColor(loop->getSecondaryColor());
      loop->getInk()->inkHline(x, y, x, loop);
      loop->setPrimaryColor(first);
    }
  }
}

void PointShape::doInkHline(int x1, int y, int x2, ToolLoop* loop)
{
  TiledMode tiledMode = loop->getTiledMode();
  int x, w, size; // width or height

  // In case the ink needs original cel coordinates, we have to
  // translate the x1/y/x2 coordinate.
  if (loop->getInk()->needsCelCoordinates()) {
    gfx::Point origin = loop->getCelOrigin();
    x1 -= origin.x;
    x2 -= origin.x;
    y -= origin.y;
  }

  // Tiled in Y axis
  if (int(tiledMode) & int(TiledMode::Y_AXIS)) {
    size = loop->getDstImage()->height();      // size = image height
    y = wrap_value(y, size);
  }
  else if (y < 0 || y >= loop->getDstImage()->height())
    return;

  // Tiled in X axis
  if (int(tiledMode) & int(TiledMode::X_AXIS)) {
    if (x1 > x2)
      return;

    size = loop->getDstImage()->width();      // size = image width
    w = x2-x1+1;
    if (w >= size)
      dither_hline(0, y, size-1, loop);
    else {
      x = x1;
      x = wrap_value(x, size);

      if (x+w-1 <= size-1)
        dither_hline(x, y, x+w-1, loop);
      else {
        dither_hline(x, y, size-1, loop);
        dither_hline(0, y, w-(size-x)-1, loop);
      }
    }
  }
  // Clipped in X axis
  else {
    if (x1 < 0)
      x1 = 0;

    if (x2 >= loop->getDstImage()->width())
      x2 = loop->getDstImage()->width()-1;

    if (x2-x1+1 < 1)
      return;

    dither_hline(x1, y, x2, loop);
  }
}

} // namespace tools
} // namespace app
