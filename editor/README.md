# Korite, o editor de sprites do Kothyn

**Este editor usa o código do [LibreSprite](https://github.com/LibreSprite/LibreSprite) 1.3, com modificações.** O LibreSprite é software livre sob a licença GNU GPL versão 2, criado a partir do Aseprite de David Capello (2001 a 2016) e mantido pelos [colaboradores do LibreSprite](fonte/CONTRIBUTORS.md) (2016 a 2026). O Kothyn não é um projeto oficial do LibreSprite nem do Aseprite.

Esta pasta tem o código completo do editor que vem no Kothyn alpha 53, sob a mesma licença: [GPLv2](LICENSE.txt). Vem sem garantia. O restante do aplicativo Kothyn não faz parte desta pasta.

## O que é de quem

| Pasta ou arquivo | O que é |
| --- | --- |
| `fonte/` | Código do LibreSprite 1.3, com as modificações |
| `mudancas-no-libresprite.diff` | Tudo o que foi modificado no LibreSprite, linha por linha |
| `dados/` | Menus e textos do LibreSprite, com a tradução completada (`traduz.py`), e a pele clássica dele, de Ilija Melentijevic e David Capello, com outras cores (`pele.py`) |
| `ger/` e `gen/` | Cabeçalhos gerados dos arquivos do LibreSprite, e o gerador |
| `ponte.cpp`, `ponte_extra.h` | Escrito para o Kothyn: liga a tela de toque ao LibreSprite |
| `casca/` | Escrito para o Kothyn: a tela de toque. `pele.png` e as peças de `pele.js` são da pele clássica do LibreSprite; a fonte sai de `ase1.pcx`, também dele, com acentos novos (`fonte_pixel.py`) |
| `terceiros/` | pixman, libwebp, giflib e tinyxml2, cada uma com a própria licença |

## Arquivos do LibreSprite modificados

- `fonte/src/app/app_brushes.h`
- `fonte/src/app/cmd/add_layer.cpp`
- `fonte/src/app/commands/cmd_background_from_layer.cpp`
- `fonte/src/app/commands/cmd_canvas_size.cpp`
- `fonte/src/app/commands/cmd_cel_properties.cpp`
- `fonte/src/app/commands/cmd_duplicate_layer.cpp`
- `fonte/src/app/commands/cmd_export_sprite_sheet.cpp`
- `fonte/src/app/commands/cmd_frame_properties.cpp`
- `fonte/src/app/commands/cmd_frame_tag_properties.cpp`
- `fonte/src/app/commands/cmd_import_sprite_sheet.cpp`
- `fonte/src/app/commands/cmd_layer_properties.cpp`
- `fonte/src/app/commands/cmd_merge_down_layer.cpp`
- `fonte/src/app/commands/cmd_new_file.cpp`
- `fonte/src/app/commands/cmd_new_frame.cpp`
- `fonte/src/app/commands/cmd_new_frame_tag.cpp`
- `fonte/src/app/commands/cmd_new_layer.cpp`
- `fonte/src/app/commands/cmd_new_layer_set.cpp`
- `fonte/src/app/commands/cmd_paste_text.cpp`
- `fonte/src/app/commands/cmd_remove_layer.cpp`
- `fonte/src/app/commands/cmd_save_file.cpp`
- `fonte/src/app/commands/filters/filter_worker.cpp`
- `fonte/src/app/crash/backup_observer.cpp`
- `fonte/src/app/document.cpp`
- `fonte/src/app/file/ase_format.cpp`
- `fonte/src/app/file/file.cpp`
- `fonte/src/app/file_selector.cpp`
- `fonte/src/app/job.cpp`
- `fonte/src/app/script/app_scripting.cpp`
- `fonte/src/app/task_manager.h`
- `fonte/src/app/tiles.cpp`
- `fonte/src/app/tiles.h`
- `fonte/src/app/tools/ink_type.h`
- `fonte/src/app/tools/point_shape.cpp`
- `fonte/src/app/tools/point_shape.h`
- `fonte/src/app/tools/stroke.h`
- `fonte/src/app/tools/symmetry.cpp`
- `fonte/src/app/tools/symmetry.h`
- `fonte/src/app/transaction.cpp`
- `fonte/src/app/transaction.h`
- `fonte/src/app/ui/context_bar.cpp`
- `fonte/src/app/ui/context_bar.h`
- `fonte/src/app/ui/devconsole_view.cpp`
- `fonte/src/app/ui/editor/brush_preview.cpp`
- `fonte/src/app/ui/editor/editor.cpp`
- `fonte/src/app/ui/editor/play_state.cpp`
- `fonte/src/app/ui/editor/standby_state.cpp`
- `fonte/src/app/ui/editor/tool_loop_impl.cpp`
- `fonte/src/app/ui/main_window.cpp`
- `fonte/src/app/ui/main_window.h`
- `fonte/src/app/ui/preview_editor.cpp`
- `fonte/src/app/ui/preview_editor.h`
- `fonte/src/app/ui/timeline.cpp`
- `fonte/src/app/ui/timeline.h`
- `fonte/src/app/util/create_cel_copy.cpp`
- `fonte/src/base/launcher.cpp`
- `fonte/src/base/thread.cpp`
- `fonte/src/cfg/cfg.cpp`
- `fonte/src/doc/anidir.cpp`
- `fonte/src/doc/anidir.h`
- `fonte/src/doc/blend_funcs.cpp`
- `fonte/src/doc/blend_mode.cpp`
- `fonte/src/doc/blend_mode.h`
- `fonte/src/doc/cel.cpp`
- `fonte/src/doc/cel_data.cpp`
- `fonte/src/doc/cel_data.h`
- `fonte/src/doc/cel_data_io.cpp`
- `fonte/src/doc/frame_tag.cpp`
- `fonte/src/doc/frame_tag.h`
- `fonte/src/doc/frame_tag_io.cpp`
- `fonte/src/doc/handle_anidir.cpp`
- `fonte/src/doc/layer.cpp`
- `fonte/src/doc/layer.h`
- `fonte/src/doc/layer_io.cpp`
- `fonte/src/doc/sprite.cpp`
- `fonte/src/doc/sprite.h`
- `fonte/src/doc/tiles.cpp`
- `fonte/src/doc/tiles.h`
- `fonte/src/doc/user_data.h`
- `fonte/src/doc/user_data_io.cpp`
- `fonte/src/ft/face.h`
- `fonte/src/render/render.cpp`
- `fonte/src/render/render.h`
- `fonte/src/she/event_queue.h`
- `fonte/src/she/sdl2/sdl2_display.cpp`
- `fonte/src/she/sdl2/sdl2_display.h`
- `fonte/src/she/sdl2/she.cpp`
- `fonte/src/ui/manager.cpp`
- `fonte/src/ui/system.cpp`
- `fonte/src/ui/window.cpp`
- `fonte/src/ui/window.h`
- `fonte/third_party/delta/Extension.hpp`
- `fonte/third_party/delta/QuickJSInterpreter.cpp`

As fontes para árabe, japonês, coreano e chinês do LibreSprite não foram incluídas, porque o editor não as usa.

## Como compilar

Precisa do Emscripten 3.1.6, CMake, Ninja e Python 3. SDL2, SDL2_image, FreeType, libpng, libjpeg e zlib são baixadas pelo próprio Emscripten.

```
./compila.sh
```

A página pronta fica em `pronto/sprite.html` e precisa ser aberta por um servidor local, por exemplo `python3 -m http.server`.
