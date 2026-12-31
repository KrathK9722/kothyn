// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// LibreSprite Document Library
// Copyright (c) 2026 KrathK9722 (Korite)
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.
//
// Tilesets, tile grids and slices. Every object here is an immutable
// snapshot: to change one, copy it, edit the copy and swap the pointer
// (that swap is what goes to the undo history).

#pragma once

#include "doc/image_ref.h"
#include "doc/object.h"
#include "doc/user_data.h"
#include "gfx/point.h"

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace doc {

  constexpr uint32_t kTileId    = 0x1fffffff;
  constexpr uint32_t kTileFlipX = 0x80000000;
  constexpr uint32_t kTileFlipY = 0x40000000;
  constexpr uint32_t kTileFlipD = 0x20000000; // swap x/y, applied before the others

  struct TileGrid {
    int w = 0, h = 0;              // size in tiles
    std::vector<uint32_t> t;       // id | flips, 0 = empty
    // Which pixels this grid describes (to know when it's outdated)
    mutable ObjectId image = 0;
    mutable ObjectVersion version = 0;
    gfx::Point pos;                // position of the cel in the canvas
    uint32_t at(int x, int y) const {
      return (x < 0 || y < 0 || x >= w || y >= h) ? 0: t[size_t(y)*w+x];
    }
  };
  typedef std::shared_ptr<const TileGrid> TileGridRef;

  struct Tileset {
    int id = 0;
    uint32_t flags = 2|4;          // .aseprite flags (4: tile 0 is the empty one, 8/16/32: match flipped tiles)
    int tw = 16, th = 16;
    int base = 1;
    std::string name;
    uint32_t extFile = 0, extId = 0;
    std::vector<ImageRef> tiles;   // tiles[0] is the empty tile
    UserData data;
    std::vector<UserData> tileData;
  };
  typedef std::shared_ptr<const Tileset> TilesetRef;

  struct SliceKey {
    int frame = 0, x = 0, y = 0, w = 0, h = 0;
    int cx = 0, cy = 0, cw = 0, ch = 0, px = 0, py = 0;
  };
  struct Slice {
    int id = 0;
    uint32_t flags = 0;            // 1: 9-slice, 2: pivot
    std::string name;
    UserData data;
    std::vector<SliceKey> keys;
    const SliceKey* at(int frame) const {
      const SliceKey* r = nullptr;
      for (const auto& k : keys) if (k.frame <= frame) r = &k;
      return r;
    }
  };

  // What the .aseprite file has besides layers, cels, tags and palettes
  struct SpriteExtra {
    std::vector<TilesetRef> sets;
    std::vector<Slice> slices;
    std::vector<std::pair<int, std::string>> raw; // chunks kept as they came
    std::string header;                           // pixel ratio and grid (10 bytes)
    UserData data;
    TilesetRef set(int id) const {
      for (const auto& s : sets) if (s->id == id) return s;
      return nullptr;
    }
  };
  typedef std::shared_ptr<const SpriteExtra> SpriteExtraRef;

  void write_tile_grid(std::ostream& os, const TileGrid* grid);
  TileGridRef read_tile_grid(std::istream& is);

} // namespace doc
