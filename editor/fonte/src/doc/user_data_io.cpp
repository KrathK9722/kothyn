// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite Document Library
// Copyright (c) 2001-2015 David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doc/user_data_io.h"

#include "base/serialization.h"
#include "doc/string_io.h"
#include "doc/user_data.h"

#include <iostream>

namespace doc {

using namespace base::serialization;
using namespace base::serialization::little_endian;

void write_user_data(std::ostream& os, const UserData& userData)
{
  write_string(os, userData.text());
  write32(os, userData.color());
  write32(os, userData.props().size());
  os.write(userData.props().data(), userData.props().size());
}

UserData read_user_data(std::istream& is)
{
  UserData userData;
  userData.setText(read_string(is));
  userData.setColor(read32(is));
  std::string props(read32(is), 0);
  if (!props.empty()) is.read(&props[0], props.size());
  userData.setProps(props);
  return userData;
}

}
