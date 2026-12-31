// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// LibreSprite Document Library
// Copyright (c) 2026 KrathK9722 (Korite)
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doc/tiles.h"

#include "base/serialization.h"

#include <iostream>

namespace doc {

using namespace base::serialization;
using namespace base::serialization::little_endian;

void write_tile_grid(std::ostream& os, const TileGrid* g)
{
  write8(os, g ? 1: 0);
  if (!g) return;
  write32(os, g->w);
  write32(os, g->h);
  write32(os, g->pos.x);
  write32(os, g->pos.y);
  write32(os, g->image);
  write32(os, g->version);
  for (uint32_t t : g->t) write32(os, t);
}

TileGridRef read_tile_grid(std::istream& is)
{
  if (!read8(is)) return nullptr;
  auto g = std::make_shared<TileGrid>();
  g->w = read32(is);
  g->h = read32(is);
  g->pos.x = int(read32(is));
  g->pos.y = int(read32(is));
  g->image = read32(is);
  g->version = read32(is);
  g->t.resize(size_t(g->w)*g->h);
  for (auto& t : g->t) t = read32(is);
  return g;
}

} // namespace doc
