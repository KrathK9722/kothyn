// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite Document Library
// Copyright (c) 2001-2015 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#pragma once

#include "base/shared_ptr.h"
#include "doc/image_ref.h"
#include "doc/object.h"
#include "doc/tiles.h"
#include "doc/with_user_data.h"

namespace doc {

  class CelData : public WithUserData {
  public:
    CelData(const ImageRef& image);
    CelData(const CelData& celData);

    const gfx::Point& position() const { return m_position; }
    int opacity() const { return m_opacity; }
    Image* image() const { return const_cast<Image*>(m_image.get()); };
    ImageRef imageRef() const { return m_image; }

    void setImage(const ImageRef& image);
    void setPosition(int x, int y) {
      m_position.x = x;
      m_position.y = y;
    }
    void setPosition(const gfx::Point& pos) { m_position = pos; }
    void setOpacity(int opacity) { m_opacity = opacity; }

    const TileGridRef& grid() const { return m_grid; }
    void setGrid(const TileGridRef& grid) { m_grid = grid; }
    int zIndex() const { return m_z; }
    void setZIndex(int z) { m_z = z; }
    // Exact bounds (16.16) of the cel extra chunk, empty if there is none
    const std::vector<uint32_t>& precise() const { return m_precise; }
    void setPrecise(const std::vector<uint32_t>& b) { m_precise = b; }
    void copyExtra(const CelData* d) { m_grid = d->m_grid; m_z = d->m_z; m_precise = d->m_precise; }

    virtual int getMemSize() const override {
      ASSERT(m_image);
      return sizeof(CelData) + m_image->getMemSize();
    }

  private:
    ImageRef m_image;
    gfx::Point m_position;      // X/Y screen position
    int m_opacity;              // Opacity level
    TileGridRef m_grid;
    int m_z = 0;
    std::vector<uint32_t> m_precise;
  };

  typedef base::SharedPtr<CelData> CelDataRef;

} // namespace doc
