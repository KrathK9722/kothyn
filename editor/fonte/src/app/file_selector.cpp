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

#include "app/file_selector.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <algorithm>
#include <cstdlib>
#endif

#include "app/app.h"
#include "app/pref/preferences.h"
#include "app/ui/file_selector.h"
#include "base/split_string.h"
#include "she/display.h"
#include "she/native_dialogs.h"
#include "she/system.h"

namespace app {

#ifdef __EMSCRIPTEN__
// Kothyn: the shell shows its own chooser, brings the bytes to the memory
// disk and answers with the path ("scale|path"), or with nothing.
EM_ASYNC_JS(char*, shell_choose_file, (const char* title, const char* path, const char* exts, int save, int resize), {
  var r = await Module.escolheArquivo(UTF8ToString(title), UTF8ToString(path), UTF8ToString(exts), !!save, !!resize);
  return stringToNewUTF8(r || "");
});
#endif

std::string show_file_selector(
  const std::string& title,
  const std::string& initialPath,
  const std::string& showExtensions,
  FileSelectorType type,
  FileSelectorDelegate* delegate)
{
#ifdef __EMSCRIPTEN__
  char* raw = shell_choose_file(title.c_str(), initialPath.c_str(), showExtensions.c_str(),
                                type == FileSelectorType::Save,
                                delegate && delegate->hasResizeCombobox());
  std::string answer = raw;
  free(raw);
  auto bar = answer.find('|');
  if (bar == std::string::npos)
    return std::string();
  if (delegate && delegate->hasResizeCombobox())
    delegate->setResizeScale(std::max(0.01, std::atof(answer.c_str())));
  return answer.substr(bar + 1);
#endif
  if (Preferences::instance().experimental.useNativeFileDialog() &&
      she::instance()->nativeDialogs()) {
    she::FileDialog* dlg =
      she::instance()->nativeDialogs()->createFileDialog();

    if (dlg) {
      std::string res;

      dlg->setTitle(title);
      dlg->setFileName(initialPath);

      if (type == FileSelectorType::Save)
        dlg->toSaveFile();
      else
        dlg->toOpenFile();

      std::vector<std::string> tokens;
      base::split_string(showExtensions, tokens, ",");
      for (const auto& tok : tokens)
        dlg->addFilter(tok, tok + " files (*." + tok + ")");

      if (dlg->show(she::instance()->defaultDisplay()))
        res = dlg->fileName();

      dlg->dispose();
      return res;
    }
  }

  FileSelector fileSelector(type, delegate);
  return fileSelector.show(title, initialPath, showExtensions);
}

} // namespace app
