// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite Document Library
// Copyright (c) 2001-2015 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doc/frame_tag_io.h"

#include "base/serialization.h"
#include "doc/frame_tag.h"
#include "doc/string_io.h"
#include "doc/user_data_io.h"

#include <iostream>
#include <memory>

namespace doc {

using namespace base::serialization;
using namespace base::serialization::little_endian;

void write_frame_tag(std::ostream& os, const FrameTag* tag)
{
  std::string name = tag->name();

  write32(os, tag->id());
  write32(os, tag->fromFrame());
  write32(os, tag->toFrame());
  write32(os, tag->color());
  write8(os, (int)tag->aniDir());
  write_string(os, tag->name());
  write16(os, tag->repeat());
  write_user_data(os, tag->userData());
}

FrameTag* read_frame_tag(std::istream& is, bool setId)
{
  ObjectId id = read32(is);
  frame_t from = read32(is);
  frame_t to = read32(is);
  color_t color = read32(is);
  AniDir aniDir = (AniDir)read8(is);
  std::string name = read_string(is);
  int repeat = read16(is);
  UserData data = read_user_data(is);

  std::unique_ptr<FrameTag> tag(new FrameTag(from, to));
  tag->setColor(color);
  tag->setAniDir(aniDir);
  tag->setName(name);
  tag->setRepeat(repeat);
  tag->setUserData(data);
  if (setId)
    tag->setId(id);
  return tag.release();
}

}
