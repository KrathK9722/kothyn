// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite Document Library
// Copyright (c) 2001-2015 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doc/cel_data_io.h"

#include "base/serialization.h"
#include "doc/cel_data.h"
#include "doc/subobjects_io.h"
#include "doc/user_data_io.h"

#include <iostream>
#include <memory>

namespace doc {

using namespace base::serialization;
using namespace base::serialization::little_endian;

void write_celdata(std::ostream& os, const CelData* celdata)
{
  write32(os, celdata->id());
  write32(os, (int16_t)celdata->position().x);
  write32(os, (int16_t)celdata->position().y);
  write8(os, celdata->opacity());
  write32(os, celdata->image()->id());
  write_user_data(os, celdata->userData());
  write16(os, uint16_t(int16_t(celdata->zIndex())));
  write8(os, celdata->precise().size());
  for (uint32_t v : celdata->precise()) write32(os, v);
  write_tile_grid(os, celdata->grid().get());
}

CelData* read_celdata(std::istream& is, SubObjectsIO* subObjects, bool setId)
{
  ObjectId id = read32(is);
  int x = read32(is);
  int y = read32(is);
  int opacity = read8(is);
  ObjectId imageId = read32(is);
  UserData userData = read_user_data(is);
  int z = int16_t(read16(is));
  std::vector<uint32_t> precise(read8(is));
  for (auto& v : precise) v = read32(is);
  TileGridRef grid = read_tile_grid(is);

  ImageRef image(subObjects->getImageRef(imageId));
  if (!image)
    return nullptr;

  std::unique_ptr<CelData> celdata(new CelData(image));
  celdata->setPosition(x, y);
  celdata->setOpacity(opacity);
  celdata->setUserData(userData);
  celdata->setZIndex(z);
  celdata->setPrecise(precise);
  celdata->setGrid(grid);
  if (setId)
    celdata->setId(id);
  return celdata.release();
}

}
