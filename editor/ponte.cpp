// Ponte entre a casca de toque do Kothyn e o motor do LibreSprite.
// Parte do LibreSprite modificado: GPL versão 2.
//
// A página chama estas funções enquanto o motor está parado esperando a vez.
// Quem muda alguma coisa só entra na fila (TaskManager::delayed) e roda no
// laço de mensagens, porque pode abrir janelas.

#include "config.h"

#include "app/app.h"
#include "app/app_menus.h"
#include "app/color.h"
#include "app/commands/command.h"
#include "app/commands/commands.h"
#include "app/commands/params.h"
#include "app/context_access.h"
#include "app/document.h"
#include "app/document_undo.h"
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
#include "ui/view.h"
#include "ui/window.h"

#include <emscripten/emscripten.h>
#include <string>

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

extern "C" {

EMSCRIPTEN_KEEPALIVE int ponte_pronto() { return pronto(); }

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
EMSCRIPTEN_KEEPALIVE void ponte_tecla(int scancode, int letra, int mod) {
  for (auto t : { she::Event::KeyDown, she::Event::KeyUp }) {
    she::Event e;
    e.setType(t);
    e.setScancode((she::KeyScancode)scancode);
    e.setModifiers((she::KeyModifiers)mod);
    e.setUnicodeChar(letra);
    she::queue_event(e);
  }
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
    auto z = render::Zoom::fromScale(escala);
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
  if (k >= 1) k = std::floor(k);
  e->setZoom(render::Zoom::fromScale(k));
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
    else if (q == "pixel") p.freehandAlgorithm(v ? app::tools::FreehandAlgorithm::PIXEL_PERFECT : app::tools::FreehandAlgorithm::REGULAR);
    App::instance()->contextBar()->updateForActiveTool();
  });
}

EMSCRIPTEN_KEEPALIVE void ponte_cor(int fundo, const char* rgb) {
  unsigned r = 0, g = 0, b = 0;
  bool vazia = !rgb || !*rgb;
  if (!vazia) sscanf(rgb, "#%02x%02x%02x", &r, &g, &b);
  depois([=] {
    auto c = vazia ? app::Color::fromMask() : app::Color::fromRgb(r, g, b);
    auto pal = app::get_current_palette();
    if (!vazia && pal) {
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
    n("opacidade", p.opacity()); n("cheia", p.filled());
    n("pixel", p.freehandAlgorithm() == app::tools::FreehandAlgorithm::PIXEL_PERFECT);
  }
  n("previa", App::instance()->mainWindow()->getPreviewEditor()->isPreviewEnabled());
  if (ColorBar::instance()) {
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
EMSCRIPTEN_KEEPALIVE void ponte_config() {      // passa os ajustes para o disco da memória
  if (!pronto()) return;
  Preferences::instance().save();
  app::flush_config_file();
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
EMSCRIPTEN_KEEPALIVE void ponte_escala(int n) {
  Preferences::instance().experimental.uiScale(n);
}
}
