// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// LibreSprite | Copyright (C) 2026 KrathK9722 (Korite)
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.
//
// Tilemaps: a tilemap cel is always a normal image (so every tool, filter
// and command works on it) plus the grid of tiles that describes it. When a
// transaction ends, sync_tiles() looks for images that changed and updates
// the grids and the tileset.

#pragma once

#include "app/cmd.h"
#include "doc/cel_data.h"
#include "doc/layer_list.h"
#include "doc/pixel_format.h"
#include "doc/tiles.h"

#include <functional>
#include <memory>
#include <vector>

namespace doc {
  class Sprite;
}

namespace app {

  enum class TileMode { Auto = 0, Manual = 1, Stack = 2 };
  extern TileMode tile_mode;

  // Actions of the shell on layers with groups: "leva", "tira", "duplica"
  extern bool (*layer_hook)(const char* action, int a, int b);
  // Asks the shell for one of its own windows. False if there is no shell.
  extern bool shell_window(const char* name, int id);

  doc::ImageRef empty_tile(const doc::Tileset& set, doc::PixelFormat format, doc::color_t mask);
  doc::ImageRef render_tile_grid(const doc::TileGrid& grid, const doc::Tileset& set, doc::PixelFormat format, doc::color_t mask);

  // Old (or new) state of what changed: swap() exchanges it with the current one.
  struct SpriteSwap {
    struct Data { doc::ObjectId id; doc::ImageRef image; gfx::Point pos; doc::TileGridRef grid; int z; int opacity; };
    struct Lay { doc::ObjectId id; int kind, level, tileset, flags; };
    doc::ObjectId sprite = 0;
    std::vector<Data> cels;
    doc::SpriteExtraRef extra;
    std::vector<Lay> layers;            // same order as the list, when it's not empty
    void keep(doc::CelData* data);      // call it before changing "data"
    void keepLayers(doc::Sprite* sprite);
    void swap();
    size_t memSize() const;
  };
  typedef std::shared_ptr<SpriteSwap> SpriteSwapRef;

  // Changes already done, with what is needed to go back. Null if there is nothing to do.
  SpriteSwapRef sync_tiles(doc::Sprite* sprite, TileMode mode);

  namespace cmd {
    // The change was already made when it's executed for the first time.
    class SwapSprite : public Cmd {
    public:
      SwapSprite(const SpriteSwapRef& s) : m_swap(s) { }
    protected:
      void onExecute() override { }
      void onUndo() override { m_swap->swap(); }
      void onRedo() override { m_swap->swap(); }
      void onFireNotifications() override;
      size_t onMemSize() const override { return sizeof(*this) + m_swap->memSize(); }
    private:
      SpriteSwapRef m_swap;
    };
  }

} // namespace app
