// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite Document Library
// Copyright (c) 2001-2015 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doc/anidir.h"

namespace doc {

std::string convert_to_string(AniDir anidir)
{
  switch (anidir) {
    case AniDir::FORWARD: return "forward";
    case AniDir::REVERSE: return "reverse";
    case AniDir::PING_PONG: return "pingpong";
    case AniDir::PING_PONG_REVERSE: return "pingpong_reverse";
  }
  return "";
}

} // namespace doc
