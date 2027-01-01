// Ponte entre a casca de toque do Kothyn e o motor do LibreSprite.
// Parte do LibreSprite modificado: GPL versão 2.
//
// A página chama estas funções enquanto o motor está parado esperando a vez.
// Quem muda alguma coisa só entra na fila (TaskManager::delayed) e roda no
// laço de mensagens, porque pode abrir janelas.

#include "config.h"

#include "app/app.h"
#include "app/app_brushes.h"
#include "app/app_menus.h"
#include "app/color.h"
#include "app/commands/command.h"
#include "app/commands/commands.h"
#include "app/commands/params.h"
#include "app/context_access.h"
#include "app/document.h"
#include "app/document_undo.h"
#include "app/cmd/add_frame_tag.h"
#include "app/cmd/remove_frame_tag.h"
#include "app/cmd/set_frame_tag_anidir.h"
#include "app/cmd/set_frame_tag_name.h"
#include "app/cmd/set_frame_tag_range.h"
#include "app/cmd/set_layer_blend_mode.h"
#include "app/cmd/set_layer_name.h"
#include "app/cmd/set_cel_opacity.h"
#include "app/cmd/set_layer_opacity.h"
#include "app/document_api.h"
#include "app/modules/gui.h"
#include "app/transaction.h"
#include "app/tiles.h"
#include "doc/frame_tag.h"
#include "doc/image.h"
#include "app/file/file.h"
#include "app/ini_file.h"
#include "app/modules/palettes.h"
#include "app/pref/preferences.h"
#include "app/task_manager.h"
#include "app/tools/active_tool.h"
#include "app/tools/tool.h"
#include "app/tools/tool_box.h"
#include "app/tools/tool_group.h"
#include "app/tools/ink.h"
#include "app/ui/app_menuitem.h"
#include "app/ui/color_bar.h"
#include "app/ui/context_bar.h"
#include "app/ui/editor/editor.h"
#include "app/ui/main_window.h"
#include "app/ui/preview_editor.h"
#include "app/ui_context.h"
#include "doc/cel.h"
#include "doc/layer.h"
#include "doc/mask.h"
#include "doc/palette.h"
#include "doc/sprite.h"
#include "render/onionskin_position.h"
#include "she/event.h"
#include "she/event_queue.h"
#include "ui/entry.h"
#include "ui/manager.h"
#include "ui/menu.h"
#include "ui/separator.h"
#include "ui/splitter.h"
#include "ui/view.h"
#include "ui/window.h"

#include <emscripten/emscripten.h>
#include <cmath>
#include <string>
#include <vector>

using namespace app;

extern void shell_wake(int turns);
namespace app { extern int shell_panels; }

static std::string saida;
static const char* da(std::string s) { saida = std::move(s); return saida.c_str(); }
static bool pronto() { return App::instance() && App::instance()->mainWindow(); }

static void aspas(std::string& o, const std::string& s) {
  static const char* h = "0123456789abcdef";
  o += '"';
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c < 32) { o += "\\u00"; o += h[c >> 4]; o += h[c & 15]; }
    else o += c;
  }
  o += '"';
}
static std::string hex(const app::Color& c) {
  if (c.getType() == app::Color::MaskType || c.getAlpha() == 0) return "";
  char b[8];
  snprintf(b, sizeof b, "#%02x%02x%02x", c.getRed(), c.getGreen(), c.getBlue());
  return b;
}
static std::string limpo(std::string s) {      // tira o & dos atalhos
  std::string o;
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '&' && i + 1 < s.size() && s[i + 1] != '&') continue;
    if (s[i] == '&') ++i;
    o += s[i];
  }
  return o;
}
// Qualquer zoom inteiro, e não só os da lista do motor, que pula de 8 para 12 e para 16.
static render::Zoom zoomExato(double k) {
  if (k >= 1) return render::Zoom(std::max(1, std::min(64, int(std::floor(k + .5)))), 1);
  return render::Zoom(1, std::max(1, std::min(32, int(std::floor(1 / std::max(k, .01) + .5)))));
}
static void depois(std::function<void()> f) {
  shell_wake(90);
  TaskManager::instance().delayed(std::move(f));
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
static Params lePar(const char* p) {           // "chave=valor\nchave=valor"
  Params r;
  std::string s = p ? p : "";
  size_t i = 0;
  while (i < s.size()) {
    size_t f = s.find('\n', i);
    if (f == std::string::npos) f = s.size();
    auto l = s.substr(i, f - i);
    auto e = l.find('=');
    if (e != std::string::npos) r.set(l.substr(0, e).c_str(), l.substr(e + 1).c_str());
    i = f + 1;
  }
  return r;
}

static void menuJson(std::string& o, ui::Widget* menu) {
  o += '[';
  bool primeiro = true;
  for (ui::Widget* w : menu->children()) {
    if (!primeiro) o += ',';
    primeiro = false;
    auto item = dynamic_cast<ui::MenuItem*>(w);
    if (!item) { o += "null"; continue; }
    o += "{\"t\":";
    aspas(o, limpo(item->text()));
    if (item->getSubmenu()) {
      o += ",\"s\":";
      menuJson(o, item->getSubmenu());
    }
    else if (auto a = dynamic_cast<AppMenuItem*>(item)) {
      if (auto c = a->getCommand()) {
        auto ctx = UIContext::instance();
        o += ",\"c\":";
        aspas(o, c->id());
        c->loadParams(a->getParams());
        ctx->updateFlags();
        bool on = false, ck = false;
        try { on = c->isEnabled(ctx); if (on) ck = c->isChecked(ctx); } catch (...) { }
        o += on ? ",\"on\":1" : ",\"on\":0";
        if (ck) o += ",\"ck\":1";
        std::string p;
        for (const auto& kv : a->getParams()) { p += kv.first; p += '='; p += kv.second; p += '\n'; }
        if (!p.empty()) { o += ",\"p\":"; aspas(o, p); }
      }
      else o += item->isEnabled() ? ",\"on\":1" : ",\"on\":0";
    }
    o += '}';
  }
  o += ']';
}
static ui::MenuItem* acha(ui::Widget* menu, const std::string& caminho) {
  size_t i = 0;
  ui::Widget* m = menu;
  while (m) {
    int n = std::atoi(caminho.c_str() + i), k = 0;
    ui::MenuItem* it = nullptr;
    for (ui::Widget* w : m->children())
      if (k++ == n) { it = dynamic_cast<ui::MenuItem*>(w); break; }
    i = caminho.find('.', i);
    if (!it || i == std::string::npos) return it;
    ++i;
    m = it->getSubmenu();
  }
  return nullptr;
}

static bool acaoCamada(const std::string& q, int a, int b, const std::string& t);
static bool acaoBloco(const std::string& q, int a, int b, const std::string& t);
static bool acaoFatia(const std::string& q, int a, int b, const std::string& t);

extern "C" {

EMSCRIPTEN_KEEPALIVE int ponte_pronto() {
  if (!app::layer_hook) app::layer_hook = [](const char* q, int a, int b) { return acaoCamada(q, a, b, ""); };
  return pronto();
}

EMSCRIPTEN_KEEPALIVE const char* ponte_menu(const char* id) {
  auto m = pronto() ? AppMenus::instance()->getById<ui::Menu>(id) : nullptr;
  if (!m) return da("[]");
  std::string o;
  menuJson(o, m);
  return da(o);
}

// Aciona um item pelo caminho ("3.2.0"), do jeito que o próprio menu faria.
EMSCRIPTEN_KEEPALIVE void ponte_menu_aciona(const char* id, const char* caminho) {
  std::string a = id, b = caminho;
  depois([a, b] {
    auto m = AppMenus::instance()->getById<ui::Menu>(a);
    auto it = m ? acha(m, b) : nullptr;
    if (!it) return;
    if (auto x = dynamic_cast<AppMenuItem*>(it)) {
      if (x->getCommand()) {
        UIContext::instance()->executeCommand(x->getCommand(), x->getParams());
        return;
      }
    }
    it->Click();
  });
}

EMSCRIPTEN_KEEPALIVE void ponte_comando(const char* nome, const char* par) {
  std::string n = nome, p = par ? par : "";
  depois([n, p] {
    if (auto c = CommandsModule::instance()->getCommandByName(n.c_str()))
      UIContext::instance()->executeCommand(c, lePar(p.c_str()));
  });
}

// tipo: 0 mover, 1 apertar, 2 soltar, 3 toque duplo. botão: 1 esquerdo, 2 direito
EMSCRIPTEN_KEEPALIVE void ponte_ponteiro(int tipo, int x, int y, int botao, double pressao, int caneta, int mod) {
  she::Event e;
  e.setType(tipo == 0 ? she::Event::MouseMove : tipo == 1 ? she::Event::MouseDown :
            tipo == 2 ? she::Event::MouseUp : she::Event::MouseDoubleClick);
  e.setPosition(gfx::Point(x, y));
  if (tipo) e.setButton(botao == 2 ? she::Event::RightButton : she::Event::LeftButton);
  e.setModifiers((she::KeyModifiers)mod);
  e.setPointerType(caneta ? she::PointerType::Pen : she::PointerType::Mouse);
  e.setPressure(caneta ? pressao : 1.0);
  shell_wake(60);
  she::queue_event(e);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
EMSCRIPTEN_KEEPALIVE void ponte_roda(int x, int y, int dx, int dy) {
  she::Event e;
  e.setType(she::Event::MouseWheel);
  e.setPosition(gfx::Point(x, y));
  e.setWheelDelta(gfx::Point(dx, dy));
  e.setModifiers(she::kKeyNoneModifier);
  shell_wake(30);
  she::queue_event(e);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
static void ponte_tecla_vai(bool desce, int scancode, int letra, int mod) {
  she::Event e;
  e.setType(desce ? she::Event::KeyDown : she::Event::KeyUp);
  e.setScancode((she::KeyScancode)scancode);
  e.setModifiers((she::KeyModifiers)mod);
  e.setUnicodeChar(letra);
  she::queue_event(e);
}
static void ponte_solta_enter(void*) {
  ponte_tecla_vai(false, she::kKeyEnter, 13, 0);
  shell_wake(30);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
EMSCRIPTEN_KEEPALIVE void ponte_tecla(int scancode, int letra, int mod) {
  ponte_tecla_vai(true, scancode, letra, mod);
  // Enter passa o foco para o botão principal; soltar no mesmo instante ainda iria para o campo.
  if (scancode == she::kKeyEnter) emscripten_async_call(ponte_solta_enter, nullptr, 70);
  else ponte_tecla_vai(false, scancode, letra, mod);
  shell_wake(30);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
EMSCRIPTEN_KEEPALIVE int ponte_codigo(int qual) {   // 0 apagar, 1 enter, 2 esc, 3 esquerda, 4 direita, 5 tab
  static const she::KeyScancode k[] = { she::kKeyBackspace, she::kKeyEnter, she::kKeyEsc, she::kKeyLeft, she::kKeyRight, she::kKeyTab };
  return k[qual];
}

// O que está embaixo do dedo: 0 nada, 1 desenho, 2 janela ou menu por cima, 3 painel.
EMSCRIPTEN_KEEPALIVE int ponte_onde(int x, int y) {
  if (!pronto()) return 0;
  auto m = ui::Manager::getDefault();
  auto w = m->pick(gfx::Point(x, y));
  if (!w) return 0;
  if (w->window() && w->window() != App::instance()->mainWindow()) return 2;
  for (auto p = w; p; p = p->parent()) {
    if (dynamic_cast<Editor*>(p)) return 1;
    if (p == App::instance()->contextBar()) return 4;
  }
  return 3;
}

EMSCRIPTEN_KEEPALIVE void ponte_cancela() {     // larga o traço que começou, sem desenhar
  depois([] { if (auto c = CommandsModule::instance()->getCommandByName("Cancel")) UIContext::instance()->executeCommand(c); });
}

// Move e aproxima numa chamada só. casas: nível de zoom absoluto (1 = 100%), 0 = não muda.
EMSCRIPTEN_KEEPALIVE void ponte_vista(int x, int y, int dx, int dy, double escala) {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  if (!e) return;
  auto v = ui::View::getView(e);
  if (dx || dy) e->setEditorScroll(v->viewScroll() - gfx::Point(dx, dy));
  if (escala > 0) {
    auto z = zoomExato(escala);
    if (z != e->zoom()) e->setZoomAndCenterInMouse(z, gfx::Point(x, y), Editor::ZoomBehavior::MOUSE);
  }
  shell_wake(30);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
// A barra de opções do motor é mais larga que o celular: anda para os lados com o dedo.
EMSCRIPTEN_KEEPALIVE void ponte_desliza(int dx) {
  auto b = pronto() ? App::instance()->contextBar() : nullptr;
  if (!b || !b->parent()) return;
  auto p = b->parent()->bounds();
  auto r = b->bounds();
  r.w = std::max(p.w, b->sizeHint().w);
  r.x = std::min(p.x, std::max(p.x + p.w - r.w, r.x + dx));
  b->setBounds(r);
  b->parent()->invalidate();
  b->invalidate();
  shell_wake(30);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}
EMSCRIPTEN_KEEPALIVE void ponte_encaixa() {     // o desenho inteiro na tela
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  if (!e || !e->sprite()) return;
  auto vp = ui::View::getView(e)->viewportBounds();
  double ex = double(vp.w) / e->sprite()->width(), ey = double(vp.h) / e->sprite()->height();
  double k = std::min(ex, ey) * 0.94;
  if (k >= 1) k = std::floor(k); else k = 1 / std::ceil(1 / k);
  e->setZoom(zoomExato(k));
  e->updateEditor();
  e->setDefaultScroll();
  e->invalidate();
  shell_wake(30);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
}

EMSCRIPTEN_KEEPALIVE void ponte_paineis(int quais) {
  shell_panels = quais;
  depois([] {
    if (!pronto()) return;
    Preferences::instance().general.visibleTimeline((shell_panels & 64) != 0);
    App::instance()->mainWindow()->applyShellPanels();
  });
}

EMSCRIPTEN_KEEPALIVE const char* ponte_ferramentas() {
  if (!pronto()) return da("[]");
  auto box = App::instance()->toolBox();
  std::string o = "[";
  const app::tools::ToolGroup* g = nullptr;
  for (auto it = box->begin(); it != box->end(); ++it) {
    app::tools::Tool* t = *it;
    if (t->getGroup() != g) {
      if (g) o += "]},";
      g = t->getGroup();
      o += "{\"g\":"; aspas(o, g->getName());
      o += ",\"t\":"; aspas(o, g->getLabel());
      o += ",\"f\":[";
    }
    else o += ',';
    o += "{\"id\":"; aspas(o, t->getId());
    o += ",\"t\":"; aspas(o, t->getText());
    o += '}';
  }
  if (g) o += "]}";
  o += ']';
  return da(o);
}
EMSCRIPTEN_KEEPALIVE void ponte_ferramenta(const char* id) {
  std::string s = id;
  depois([s] {
    if (auto t = App::instance()->toolBox()->getToolById(s))
      App::instance()->activeToolManager()->setSelectedTool(t);
  });
}

// qual: tamanho, forma, angulo, tolerancia, contiguo, pixel (traço sem dobras), cheia
EMSCRIPTEN_KEEPALIVE void ponte_ajuste(const char* qual, int v) {
  std::string q = qual;
  depois([q, v] {
    auto t = App::instance()->activeTool();
    if (!t) return;
    auto& p = Preferences::instance().tool(t);
    if (q == "tamanho") p.brush.size(std::max(1, std::min(64, v)));
    else if (q == "forma") p.brush.type((app::gen::BrushType)v);
    else if (q == "angulo") p.brush.angle(v);
    else if (q == "tolerancia") p.tolerance(v);
    else if (q == "contiguo") p.contiguous(v != 0);
    else if (q == "opacidade") p.opacity(v);
    else if (q == "cheia") p.filled(v != 0);
    else if (q == "tinta") p.ink(app::tools::InkType(v));
    else if (q == "pixel") p.freehandAlgorithm(app::tools::FreehandAlgorithm(std::max(0, std::min(2, v))));
    App::instance()->contextBar()->updateForActiveTool();
  });
}

EMSCRIPTEN_KEEPALIVE void ponte_cor(int fundo, const char* rgb) {
  unsigned r = 0, g = 0, b = 0, a = 255;
  bool vazia = !rgb || !*rgb;
  if (!vazia) sscanf(rgb, "#%02x%02x%02x%02x", &r, &g, &b, &a);
  depois([=] {
    auto c = vazia ? app::Color::fromMask() : app::Color::fromRgb(r, g, b, a);
    auto pal = app::get_current_palette();
    if (!vazia && a == 255 && pal) {
      int i = pal->findExactMatch(r, g, b, 255, -1);
      if (i >= 0) c = app::Color::fromIndex(i);
    }
    if (fundo) Preferences::instance().colorBar.bgColor(c);
    else Preferences::instance().colorBar.fgColor(c);
  });
}
EMSCRIPTEN_KEEPALIVE const char* ponte_paleta() {
  auto pal = pronto() ? app::get_current_palette() : nullptr;
  std::string o = "[";
  if (pal)
    for (int i = 0; i < pal->size(); ++i) {
      auto c = pal->getEntry(i);
      char b[14];
      snprintf(b, sizeof b, "%s\"#%02x%02x%02x\"", i ? "," : "", doc::rgba_getr(c), doc::rgba_getg(c), doc::rgba_getb(c));
      o += b;
    }
  o += ']';
  return da(o);
}

EMSCRIPTEN_KEEPALIVE const char* ponte_estado() {
  if (!pronto()) return da("{}");
  std::string o = "{";
  auto ctx = UIContext::instance();
  auto doc = ctx->activeDocument();
  auto n = [&o](const char* k, int v) { o += ",\""; o += k; o += "\":"; o += std::to_string(v); };
  o += "\"docs\":" + std::to_string(int(ctx->documents().size()));
  auto w = ui::Manager::getDefault()->getForegroundWindow();
  n("janela", w && w != App::instance()->mainWindow());
  auto foco = dynamic_cast<ui::Entry*>(ui::Manager::getDefault()->getFocus());
  n("escreve", foco && !foco->isReadOnly());
  if (doc && doc->sprite()) {
    auto s = doc->sprite();
    n("id", int(doc->id()));
    o += ",\"arquivo\":"; aspas(o, doc->filename());
    n("mod", doc->isModified());
    n("l", s->width()); n("a", s->height());
    n("modo", int(s->pixelFormat()));
    n("quadros", s->totalFrames());
    n("desfaz", doc->undoHistory()->canUndo());
    n("refaz", doc->undoHistory()->canRedo());
    n("mascara", doc->isMaskVisible());
    n("camadas", s->countLayers());
    if (auto e = ctx->activeEditor()) {
      n("quadro", e->frame() + 1);
      n("toca", e->isPlaying());
      n("zoom", int(e->zoom().scale() * 1000));
      n("mexendo", e->isMovingPixels());
      if (e->layer()) {
        o += ",\"camada\":"; aspas(o, e->layer()->name());
        n("visivel", e->layer()->isVisible());
        n("editavel", e->layer()->isEditable());
        n("tipo", int(e->layer()->kind())); n("refe", e->layer()->isReference());
      }
    }
    auto& dp = Preferences::instance().document(doc);
    n("cebola", dp.onionskin.active());
    n("simetria", int(dp.symmetry.mode()));
    n("grade", dp.show.grid());
    n("gradePixel", dp.show.pixelGrid());
    n("ladrilho", int(dp.tiled.mode()));
  }
  if (auto t = App::instance()->activeTool()) {
    auto& p = Preferences::instance().tool(t);
    o += ",\"ferramenta\":"; aspas(o, t->getId());
    n("tamanho", p.brush.size()); n("forma", int(p.brush.type())); n("angulo", p.brush.angle());
    n("tolerancia", p.tolerance()); n("contiguo", p.contiguous());
    n("tinta", int(p.ink()));
    n("opacidade", p.opacity()); n("cheia", p.filled());
    n("pixel", int(p.freehandAlgorithm()));
  }
  n("previa", App::instance()->mainWindow()->getPreviewEditor()->isPreviewEnabled());
  if (auto w = App::instance()->mainWindow()->getPreviewEditor(); w->isPreviewEnabled() && w->isVisible()) {
    auto r = w->bounds();
    o += ",\"previaR\":[" + std::to_string(r.x) + "," + std::to_string(r.y) + "," + std::to_string(r.w) + "," + std::to_string(r.h) + "]";
  }
  if (ColorBar::instance()) {
    n("corA", ColorBar::instance()->getFgColor().getAlpha()); n("fundoA", ColorBar::instance()->getBgColor().getAlpha());
    o += ",\"cor\":"; aspas(o, hex(ColorBar::instance()->getFgColor()));
    o += ",\"corFundo\":"; aspas(o, hex(ColorBar::instance()->getBgColor()));
  }
  if (auto pal = app::get_current_palette()) {
    unsigned h = 5381;
    for (int i = 0; i < pal->size(); ++i) h = h * 33 + pal->getEntry(i);
    n("paleta", int(h & 0x7fffffff));
  }
  o += '}';
  return da(o);
}

// Abre um arquivo que a casca já pôs no disco da memória.
EMSCRIPTEN_KEEPALIVE void ponte_abre(const char* arq) {
  std::string a = arq;
  depois([a] {
    Params p;
    p.set("filename", a.c_str());
    UIContext::instance()->executeCommand(CommandsModule::instance()->getCommandByName("OpenFile"), p);
  });
}
// Grava uma cópia do desenho aberto no caminho dado, sem perguntar. fim(código) avisa a página.
EMSCRIPTEN_KEEPALIVE void ponte_grava(const char* arq, int copia, int pedido) {
  std::string a = arq;
  depois([a, copia, pedido] {
    int ok = 0;
    if (auto doc = UIContext::instance()->activeDocument()) {
      try {
        if (copia) {                            // não mexe no nome, no estado nem nos ajustes do desenho
          std::unique_ptr<FileOp> f(FileOp::createSaveDocumentOperation(UIContext::instance(), doc, a.c_str(), ""));
          if (f) { f->operate(); f->done(); ok = !f->hasError(); }
        }
        else {
          Params p;
          p.set("filename", a.c_str());
          UIContext::instance()->executeCommand(CommandsModule::instance()->getCommandByName("SaveFileAs"), p);
          ok = 1;
        }
      } catch (...) { }
    }
    EM_ASM({ Module.gravou($0, $1); }, pedido, ok);
  });
}
EMSCRIPTEN_KEEPALIVE void ponte_limpo() {       // já está guardado no projeto
  if (auto d = pronto() ? UIContext::instance()->activeDocument() : nullptr) d->markAsSaved();
}
// O motor escreveu, mas o arquivo não chegou ao celular: o desenho volta a contar como não guardado.
EMSCRIPTEN_KEEPALIVE void ponte_sujo() {
  if (auto d = pronto() ? UIContext::instance()->activeDocument() : nullptr) d->impossibleToBackToSavedState();
}
EMSCRIPTEN_KEEPALIVE void ponte_config() {      // passa os ajustes para o disco da memória
  if (!pronto()) return;
  Preferences::instance().save();
  app::flush_config_file();
  App::instance()->brushes().saveNow();
}
// Tamanho da janela aberta por cima, para a casca abrir espaço quando ela não couber.
EMSCRIPTEN_KEEPALIVE int ponte_janela(int altura) {
  if (!pronto()) return 0;
  int maior = 0;
  for (auto c : ui::Manager::getDefault()->children()) {
    auto w = dynamic_cast<ui::Window*>(c);
    if (!w || w == App::instance()->mainWindow() || !w->isVisible()) continue;
    auto t = w->sizeHint();
    maior = std::max(maior, altura ? std::max(t.h, w->bounds().h) : std::max(t.w, w->bounds().w));
  }
  return maior;
}
// Fecha a janela solta que estiver por cima. Devolve 0 se não havia nenhuma.
EMSCRIPTEN_KEEPALIVE int ponte_fecha_solta() {
  if (!pronto()) return 0;
  ui::Window* w = nullptr;
  for (auto c : ui::Manager::getDefault()->children())
    if (auto x = dynamic_cast<ui::Window*>(c))
      if (x != App::instance()->mainWindow() && x->isVisible() && x != App::instance()->mainWindow()->getPreviewEditor() && x->sizeHint().h > 8 && x->hasText()) { w = x; break; }
  if (!w) return 0;
  auto id = w;
  depois([id] {
    for (auto c : ui::Manager::getDefault()->children()) if (c == id) { id->closeWindow(nullptr); return; }
  });
  return 1;
}
// Traz para dentro da tela a janela que ficou com uma parte de fora.
EMSCRIPTEN_KEEPALIVE void ponte_ajeita() {
  depois([] {
    std::vector<ui::Window*> v;
    for (auto c : ui::Manager::getDefault()->children())
      if (auto w = dynamic_cast<ui::Window*>(c))
        if (w != App::instance()->mainWindow() && w->isVisible()) v.push_back(w);
    for (auto w : v) w->keepOnScreen();
  });
}
// Camadas e quadros: lado (0 baixo, 1 direita, 2 esquerda, 3 cima) e espaço em % da área.
EMSCRIPTEN_KEEPALIVE void ponte_tempo(int lado, double parte) {
  depois([=] { if (pronto()) App::instance()->mainWindow()->placeTimeline(lado, parte); });
}
// Largura do painel completo de cores, em pixels.
EMSCRIPTEN_KEEPALIVE void ponte_larga(int px) {
  depois([=] {
    if (!pronto()) return;
    auto s = dynamic_cast<ui::Splitter*>(App::instance()->mainWindow()->shellPanel(2)->parent());
    if (s) { s->setPosition(px); s->layout(); s->invalidate(); }
  });
}
// Onde está cada painel: [divisor, camadas e quadros, cores, desenho], cada um [x,y,l,a] ou 0.
EMSCRIPTEN_KEEPALIVE const char* ponte_areas() {
  if (!pronto()) return da("[0,0,0,0]");
  std::string o = "[";
  for (int i = 0; i < 4; ++i) {
    auto w = App::instance()->mainWindow()->shellPanel(i);
    if (i) o += ',';
    if (!w || !w->isVisible()) { o += '0'; continue; }
    auto r = w->bounds();
    char b[64];
    snprintf(b, sizeof b, "[%d,%d,%d,%d]", r.x, r.y, r.w, r.h);
    o += b;
  }
  o += ']';
  return da(o);
}
// Camadas, quadros e etiquetas para o painel de toque. As camadas vêm de baixo para cima.
EMSCRIPTEN_KEEPALIVE const char* ponte_quadros() {
  auto doc = pronto() ? UIContext::instance()->activeDocument() : nullptr;
  auto s = doc ? doc->sprite() : nullptr;
  auto e = UIContext::instance()->activeEditor();
  if (!s || !e) return da("null");
  std::string o = "{\"cam\":[";
  std::vector<doc::Layer*> v;
  s->getLayersList(v);
  auto niveis = doc::layer_levels(s->folder()->getLayersList());
  std::string zs;
  int at = -1;
  for (size_t i = 0; i < v.size(); ++i) {
    auto l = v[i];
    if (l == e->layer()) at = int(i);
    if (i) o += ',';
    o += "{\"n\":"; aspas(o, l->name());
    o += ",\"v\":" + std::to_string(int(l->hasFlags(doc::LayerFlags::Visible))) + ",\"e\":" + std::to_string(int(l->hasFlags(doc::LayerFlags::Editable))) +
         ",\"k\":" + std::to_string(int(l->kind())) + ",\"l\":" + std::to_string(niveis[i]) + ",\"some\":" + std::to_string(int(!l->isVisible())) +
         ",\"fe\":" + std::to_string(int(l->hasFlags(doc::LayerFlags::Collapsed))) + ",\"r\":" + std::to_string(int(l->isReference())) + ",\"cl\":" + std::to_string(int(l->isClipped())) + ",\"ts\":" + std::to_string(l->tileset()) +
         ",\"f\":" + std::to_string(int(l->isBackground()));
    if (auto im = dynamic_cast<doc::LayerImage*>(l))
      o += ",\"o\":" + std::to_string(im->opacity()) + ",\"b\":" + std::to_string(int(im->blendMode()));
    o += ",\"c\":[";
    for (doc::frame_t f = 0; f < s->totalFrames(); ++f) {
      if (f) o += ',';
      auto c = l->isImage() ? l->cel(f) : nullptr;
      if (!c || !c->image()) { o += '0'; continue; }
      if (int z = c->data()->zIndex()) zs += (zs.empty() ? "\"" : ",\"") + std::to_string(i) + "_" + std::to_string(f) + "\":" + std::to_string(z);
      unsigned h = c->image()->id() * 2654435761u ^ c->image()->version() * 40503u ^ unsigned(c->x() * 7919 + c->y() * 104729);
      o += std::to_string((h & 0x3fffffff) + 1);
    }
    o += "]}";
  }
  o += "],\"zs\":{" + zs + "},\"ms\":[";
  for (doc::frame_t f = 0; f < s->totalFrames(); ++f) {
    if (f) o += ',';
    o += std::to_string(s->frameDuration(f));
  }
  o += "],\"et\":[";
  bool p = true;
  for (auto t : s->frameTags()) {
    if (!p) o += ',';
    p = false;
    char b[160];
    snprintf(b, sizeof b, "{\"id\":%d,\"a\":%d,\"z\":%d,\"d\":%d,\"rp\":%d,\"cor\":\"#%02x%02x%02x\",\"n\":", int(t->id()), int(t->fromFrame()), int(t->toFrame()),
             int(t->aniDir()), t->repeat(), doc::rgba_getr(t->color()), doc::rgba_getg(t->color()), doc::rgba_getb(t->color()));
    o += b; aspas(o, t->name()); o += '}';
  }
  auto& os = Preferences::instance().document(doc).onionskin;
  o += "],\"cam_at\":" + std::to_string(at) + ",\"q_at\":" + std::to_string(int(e->frame())) + ",\"toca\":" + std::to_string(int(e->isPlaying()));
  o += ",\"ceb\":{\"antes\":" + std::to_string(os.prevFrames()) + ",\"depois\":" + std::to_string(os.nextFrames()) + ",\"forca\":" + std::to_string(os.opacityBase()) +
       ",\"passo\":" + std::to_string(os.opacityStep()) + ",\"tom\":" + std::to_string(int(os.type())) + ",\"so\":" + std::to_string(int(os.currentLayer())) +
       ",\"frente\":" + std::to_string(int(os.position())) + "}}";
  return da(o);
}
// O cel atual: [x, y, largura, altura, opacidade], ou null.
EMSCRIPTEN_KEEPALIVE const char* ponte_cel() {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  auto l = e ? e->layer() : nullptr;
  auto c = l ? l->cel(e->frame()) : nullptr;
  if (!c || !c->image()) return da("null");
  char b[96];
  snprintf(b, sizeof b, "[%d,%d,%d,%d,%d]", c->x(), c->y(), c->image()->width(), c->image()->height(), c->opacity());
  return da(b);
}
// Miniatura RGBA de um pedaço da animação, no tamanho pedido. Devolve onde ela está na memória.
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_mini(int cam, int quadro, int w, int h) {
  static std::vector<uint8_t> px;
  px.assign(size_t(w) * h * 4, 0);
  auto d = pronto() ? UIContext::instance()->activeDocument() : nullptr;
  auto s = d ? d->sprite() : nullptr;
  auto l = s ? s->indexToLayer(doc::LayerIndex(cam)) : nullptr;
  auto c = l && l->isImage() ? l->cel(quadro) : nullptr;
  if (!c || !c->image()) return px.data();
  auto im = c->image();
  auto pal = s->palette(quadro);
  double k = std::max(double(s->width()) / w, double(s->height()) / h);
  double ox = (s->width() - w * k) / 2, oy = (s->height() - h * k) / 2;
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      int u = int(std::floor(ox + (x + .5) * k)) - c->x(), v = int(std::floor(oy + (y + .5) * k)) - c->y();
      if (u < 0 || v < 0 || u >= im->width() || v >= im->height()) continue;
      auto q = im->getPixel(u, v);
      auto o = &px[(size_t(y) * w + x) * 4];
      if (im->pixelFormat() == doc::IMAGE_GRAYSCALE) { o[0] = o[1] = o[2] = doc::graya_getv(q); o[3] = doc::graya_geta(q); continue; }
      if (im->pixelFormat() == doc::IMAGE_INDEXED) {
        if (!l->isBackground() && q == im->maskColor()) continue;
        q = pal->getEntry(q);
      }
      o[0] = doc::rgba_getr(q); o[1] = doc::rgba_getg(q); o[2] = doc::rgba_getb(q); o[3] = doc::rgba_geta(q);
    }
  return px.data();
}
// Uma ação do painel de camadas e quadros. Tudo que muda o desenho entra no desfazer.
EMSCRIPTEN_KEEPALIVE void ponte_faz(const char* qual, int a, int b, const char* txt) {
  std::string q = qual, t = txt ? txt : "";
  depois([=] {
    auto ctx = UIContext::instance();
    auto e = pronto() ? ctx->activeEditor() : nullptr;
    auto d = ctx->activeDocument();
    if (!e || !d || !d->sprite()) return;
    auto s = d->sprite();
    if (e->isPlaying()) e->stop();
    auto l = s->indexToLayer(doc::LayerIndex(a));
    if (q == "camada") { if (l) e->setLayer(l); return; }
    if (q == "quadro") { if (a >= 0 && a < s->totalFrames()) e->setFrame(a); return; }
    if (q == "ver" || q == "tranca") {
      if (!l) return;
      if (q == "ver") l->setVisible(b != 0); else l->setEditable(b != 0);
      update_screen_for_document(d);
      return;
    }
    if (q == "cebola") {
      auto& o = Preferences::instance().document(d).onionskin;
      if (t == "antes") o.prevFrames(a);
      else if (t == "depois") o.nextFrames(a);
      else if (t == "forca") o.opacityBase(a);
      else if (t == "passo") o.opacityStep(a);
      else if (t == "tom") o.type(decltype(o.type())(a));
      else if (t == "so") o.currentLayer(a != 0);
      else if (t == "frente") o.position(render::OnionskinPosition(a));
      update_screen_for_document(d);
      return;
    }
    if (acaoBloco(q, a, b, t) || acaoFatia(q, a, b, t) || acaoCamada(q, a, b, t)) { update_screen_for_document(d); return; }
    try {
      ContextWriter w(ctx, 500);
      Transaction tr(ctx, "Camadas e quadros", ModifyDocument);
      DocumentApi api = d->getApi(tr);
      auto im = dynamic_cast<doc::LayerImage*>(l);
      if (q == "nome" && l) tr.execute(new cmd::SetLayerName(l, t));
      else if (q == "opacidade" && im) tr.execute(new cmd::SetLayerOpacity(im, std::max(0, std::min(255, b))));
      else if (q == "mistura" && im) tr.execute(new cmd::SetLayerBlendMode(im, doc::BlendMode(b)));
      else if (q == "tira" && l && s->countLayers() > 1) {
        auto n = l->getPrevious() ? l->getPrevious() : l->getNext();
        if (e->layer() == l) e->setLayer(n);
        api.removeLayer(l);
      }
      else if (q == "ms" && a < s->totalFrames()) api.setFrameDuration(s, a, std::max(1, std::min(65535, b)));
      else if (q == "msTodos") api.setFrameRangeDuration(s, 0, s->lastFrame(), std::max(1, std::min(65535, b)));
      else if (q == "levaQ" && a != b) { api.moveFrame(s, a, b > a ? b + 1 : b); }
      else if (q == "tiraQ" && s->totalFrames() > 1) api.removeFrame(s, a);
      else if (q == "celOp" && im && im->cel(a < 0 ? 0 : e->frame())) tr.execute(new cmd::SetCelOpacity(im->cel(e->frame()), std::max(0, std::min(255, b))));
      else if (q == "celPos" && im && im->cel(e->frame())) { auto c = im->cel(e->frame()); int x = 0, y = 0; sscanf(t.c_str(), "%d,%d", &x, &y); api.setCelPosition(s, c, x, y); }
      else if (q == "limpa" && im) api.clearCel(im, b);
      else if (q == "tagNova") {
        auto g = new doc::FrameTag(std::min(a, b), std::max(a, b));
        g->setName(t);
        g->setColor(doc::rgba(0x7f, 0xa9, 0xbd, 255));
        tr.execute(new cmd::AddFrameTag(s, g));
      }
      else if (q == "tagTira" || q == "tagNome" || q == "tagDir" || q == "tagDe" || q == "tagAte" || q == "tagRep") {
        doc::FrameTag* g = nullptr;
        for (auto x : s->frameTags()) if (int(x->id()) == a) g = x;
        if (!g) return;
        if (q == "tagTira") tr.execute(new cmd::RemoveFrameTag(s, g));
        else if (q == "tagRep") {
          // o mesmo valor troca de lugar ao desfazer e refazer
          class Rep : public app::Cmd {
          public:
            Rep(doc::ObjectId i, int n) : id(i), v(n) { }
          protected:
            void onExecute() override { if (auto g = doc::get<doc::FrameTag>(id)) { int x = g->repeat(); g->setRepeat(v); v = x; } }
            void onUndo() override { onExecute(); }
            void onRedo() override { onExecute(); }
          private:
            doc::ObjectId id; int v;
          };
          tr.execute(new Rep(g->id(), std::max(0, std::min(65535, b))));
        }
        else if (q == "tagNome") tr.execute(new cmd::SetFrameTagName(g, t));
        else if (q == "tagDir") tr.execute(new cmd::SetFrameTagAniDir(g, doc::AniDir(b)));
        else {
          int de = g->fromFrame(), ate = g->toFrame();
          if (q == "tagDe") de = std::max(0, std::min(b, ate)); else ate = std::min(int(s->lastFrame()), std::max(b, de));
          tr.execute(new cmd::SetFrameTagRange(g, de, ate));
        }
      }
      else return;
      tr.commit();
      if (q == "levaQ") e->setFrame(b);
    } catch (const std::exception&) { return; }
    update_screen_for_document(d);
  });
}
// Desenhos abertos, na ordem das abas.
EMSCRIPTEN_KEEPALIVE const char* ponte_docs() {
  std::string o = "[";
  if (pronto()) {
    auto at = UIContext::instance()->activeDocument();
    bool p = true;
    for (auto x : UIContext::instance()->documents()) {
      auto d = static_cast<app::Document*>(x);
      if (!p) o += ',';
      p = false;
      o += "{\"id\":" + std::to_string(d->id()) + ",\"mod\":" + std::to_string(int(d->isModified())) +
           ",\"at\":" + std::to_string(int(d == at)) + ",\"p\":";
      aspas(o, d->filename());
      o += '}';
    }
  }
  o += ']';
  return da(o);
}
static app::Document* achaDoc(int id) {
  for (auto x : UIContext::instance()->documents())
    if (int(x->id()) == id) return static_cast<app::Document*>(x);
  return nullptr;
}
EMSCRIPTEN_KEEPALIVE void ponte_vai(int id) {
  depois([id] { if (auto d = achaDoc(id)) UIContext::instance()->setActiveDocument(d); });
}
// Fecha sem perguntar: quem pergunta é a casca.
EMSCRIPTEN_KEEPALIVE void ponte_fecha(int id) {
  depois([id] {
    auto ctx = UIContext::instance();
    auto d = achaDoc(id);
    if (!d) return;
    auto antes = ctx->activeDocument();
    ctx->setActiveDocument(d);
    d->markAsSaved();
    ctx->executeCommand(CommandsModule::instance()->getCommandByName("CloseFile"));
    if (antes && antes != d) ctx->setActiveDocument(antes);
  });
}
// Ajustes do desenho aberto, pelo nome.
EMSCRIPTEN_KEEPALIVE void ponte_vista_ajuste(const char* qual, int v) {
  std::string q = qual;
  depois([q, v] {
    auto d = pronto() ? UIContext::instance()->activeDocument() : nullptr;
    if (!d) return;
    auto& p = Preferences::instance().document(d);
    if (q == "simetria") { Preferences::instance().symmetryMode.enabled(true); if (d->sprite() && !p.symmetry.xAxis() && !p.symmetry.yAxis()) { p.symmetry.xAxis(d->sprite()->width() / 2); p.symmetry.yAxis(d->sprite()->height() / 2); } p.symmetry.mode(app::gen::SymmetryMode(v)); }
    else if (q == "grade") p.show.grid(v != 0);
    else if (q == "gradePixel") p.show.pixelGrid(v != 0);
    else if (q == "ladrilho") p.tiled.mode(filters::TiledMode(v));
    else if (q == "cebola") p.onionskin.active(v != 0);
    update_screen_for_document(d);
  });
}
EMSCRIPTEN_KEEPALIVE void ponte_escala(int n) {
  Preferences::instance().experimental.uiScale(n);
}
}

namespace app { extern bool shell_no_finger; }
#include "ponte_extra.h"
