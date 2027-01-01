// Ponte, segunda parte: grupos, blocos (tilemap), fatias, filtros, referência e exportação.
// Parte do LibreSprite modificado: GPL versão 2.
#include "app/cmd/add_cel.h"
#include "app/cmd/add_layer.h"
#include "app/tiles.h"
#include "app/util/create_cel_copy.h"
#include "doc/primitives.h"
#include "app/app.h"
#include "app/app_brushes.h"
#include "app/brush_slot.h"
#include "app/tools/active_tool.h"
#include "app/tools/ink.h"
#include "app/tools/point_shape.h"
#include "app/tools/tool_box.h"
#include "app/ui/context_bar.h"
#include "doc/brush.h"
#include "doc/cels_range.h"
#include "render/quantization.h"
#include "render/render.h"
#include "gfx/clip.h"
#include "gfx/color.h"
#include "she/display.h"
#include "she/surface.h"
#include <algorithm>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>

typedef std::vector<doc::SliceKey> Chaves;
static std::vector<std::string> corta(const std::string& s, char c) {
  std::vector<std::string> v(1);
  for (char x : s) if (x == c) v.emplace_back(); else v.back() += x;
  return v;
}
static std::vector<int> numeros(const std::string& s) {
  std::vector<int> v;
  if (!s.empty()) for (auto& x : corta(s, ',')) v.push_back(std::atoi(x.c_str()));
  return v;
}
static app::Document* docAt() { return pronto() ? UIContext::instance()->activeDocument() : nullptr; }

// Uma mudança no desenho aberto, que entra no desfazer. "f" devolve falso para desistir.
template<typename F> static bool muda(const char* nome, F f) {
  auto ctx = UIContext::instance();
  auto d = docAt();
  if (!d || !d->sprite()) return false;
  bool ok = false;
  try {
    ContextWriter w(ctx, 500);
    Transaction tr(ctx, nome, ModifyDocument);
    DocumentApi api = d->getApi(tr);
    ok = f(d->sprite(), tr, api);
    if (ok) tr.commit();
  } catch (const std::exception&) { return false; }
  update_screen_for_document(d);
  return ok;
}

typedef std::vector<std::pair<doc::Layer*, int>> Ordem;      // camada e nível, de baixo para cima
static Ordem ordemDe(doc::Sprite* s) {
  Ordem o;
  const auto& l = s->folder()->getLayersList();
  auto v = doc::layer_levels(l);
  for (size_t i = 0; i < l.size(); ++i) o.push_back({ l[i], v[i] });
  return o;
}
// Primeira camada do bloco: num grupo, a mais de baixo que está dentro dele.
static int comeco(const Ordem& o, int g) {
  int i = g;
  if (o[g].first->isGroup()) while (i > 0 && o[i - 1].second > o[g].second) --i;
  return i;
}
static void poeOrdem(doc::Sprite* s, Transaction& tr, const Ordem& o, std::function<void(SpriteSwap::Lay&, doc::Layer*)> mexe = nullptr) {
  auto sw = std::make_shared<SpriteSwap>();
  sw->sprite = s->id();
  for (auto& x : o) {
    SpriteSwap::Lay l { x.first->id(), int(x.first->kind()), x.second, x.first->tileset(), int(x.first->flags()) };
    if (mexe) mexe(l, x.first);
    sw->layers.push_back(l);
  }
  sw->swap();
  tr.execute(new cmd::SwapSprite(sw));
}
static void poeExtra(doc::Sprite* s, Transaction& tr, std::shared_ptr<doc::SpriteExtra> e) {
  auto sw = std::make_shared<SpriteSwap>();
  sw->sprite = s->id();
  sw->extra = e;
  sw->swap();
  tr.execute(new cmd::SwapSprite(sw));
}
static std::shared_ptr<doc::SpriteExtra> copiaExtra(doc::Sprite* s) { return std::make_shared<doc::SpriteExtra>(*s->extra()); }

static bool acaoCamada(const std::string& q, int a, int b, const std::string& t) {
  auto ctx = UIContext::instance();
  auto e = ctx->activeEditor();
  auto s0 = docAt() ? docAt()->sprite() : nullptr;
  if (!s0 || !e) return false;
  Ordem o = ordemDe(s0);
  int n = int(o.size());
  if (q == "abre") {                                     // recolher um grupo não muda o desenho
    if (a >= 0 && a < n) o[a].first->switchFlags(doc::LayerFlags::Collapsed, b != 0);
    return true;
  }
  auto vale = [&](int i) { return i >= 0 && i < n; };
  auto bloco = [&](int de, int ate, int para, int nivel) {  // leva [de, ate] para antes de "para"
    Ordem m(o.begin() + de, o.begin() + ate + 1), r;
    int dif = nivel - o[ate].second;
    for (auto& x : m) x.second += dif;
    for (int i = 0; i <= n; ++i) {
      if (i == para) r.insert(r.end(), m.begin(), m.end());
      if (i < n && (i < de || i > ate)) r.push_back(o[i]);
    }
    return r;
  };
  if (q == "grupoNovo") {                                // junta de a até b
    if (!vale(a) || !vale(b)) return true;
    int de = comeco(o, std::min(a, b)), ate = std::max(a, b), nv = 999;
    for (int i = de; i <= ate; ++i) {
      if (o[i].first->isBackground()) { if (i == de && de < ate) { ++de; continue; } return true; }
      nv = std::min(nv, o[i].second);
    }
    for (bool m = true; m;) {                             // não corta um grupo no meio
      m = false;
      for (int i = de; i <= ate; ++i) if (o[i].first->isGroup() && comeco(o, i) < de) { de = comeco(o, i); m = true; }
      while (o[ate].second > nv && ate + 1 < n) { ++ate; m = true; }
    }
    doc::LayerImage* g = nullptr;
    muda("Grupo novo", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
      g = new doc::LayerImage(s);
      g->setKind(doc::LayerKind::Group);
      g->setName(t.empty() ? "Grupo" : t);
      g->setLevel(nv);
      api.addLayer(s->folder(), g, o[ate].first);
      Ordem r;
      for (int i = 0; i < n; ++i) {
        r.push_back({ o[i].first, o[i].second + (i >= de && i <= ate ? 1 : 0) });
        if (i == ate) r.push_back({ g, nv });
      }
      poeOrdem(s, tr, r);
      return true;
    });
    return true;
  }
  if (q == "grupoVazio" || q == "blocosNova") {
    doc::LayerImage* g = nullptr;
    muda(q == "grupoVazio" ? "Grupo novo" : "Camada de blocos nova", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
      auto p = corta(t, '\t');                             // nome, largura, altura, conjunto que já existe
      g = new doc::LayerImage(s);
      auto at = e->layer();
      bool dentro = at && at->isGroup() && !at->hasFlags(doc::LayerFlags::Collapsed);
      g->setLevel(at ? at->level() + (dentro ? 1 : 0) : 0);
      if (q == "grupoVazio") { g->setKind(doc::LayerKind::Group); g->setName(p[0].empty() ? "Grupo" : p[0]); }
      else {
        int id = p.size() > 3 ? std::atoi(p[3].c_str()) : -1;
        if (!s->extra()->set(id)) {
          auto x = copiaExtra(s);
          auto c = std::make_shared<doc::Tileset>();
          id = 0;
          for (auto& y : x->sets) id = std::max(id, y->id + 1);
          c->id = id;
          c->name = p[0];
          c->tw = std::max(1, std::min(1024, std::atoi(p[1].c_str())));
          c->th = std::max(1, std::min(1024, std::atoi(p[2].c_str())));
          c->tiles.push_back(empty_tile(*c, s->pixelFormat(), s->transparentColor()));
          x->sets.push_back(c);
          poeExtra(s, tr, x);
        }
        g->setKind(doc::LayerKind::Tilemap);
        g->setTileset(id);
        g->setName(p[0].empty() ? "Blocos" : p[0]);
        auto c = s->extra()->set(id);
        Preferences::instance().document(docAt()).grid.bounds(gfx::Rect(0, 0, c->tw, c->th));
      }
      api.addLayer(s->folder(), g, dentro ? at->getPrevious() : at);
      return true;
    });
    if (g) e->setLayer(g);
    return true;
  }
  if (!vale(a)) return false;
  auto l = o[a].first;
  if (q == "grupoDesfaz") {
    if (!l->isGroup()) return true;
    int de = comeco(o, a);
    muda("Desfazer grupo", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
      if (s->countLayers() < 2) return false;
      for (int i = de; i < a; ++i) --o[i].second;
      poeOrdem(s, tr, o);
      if (e->layer() == l) e->setLayer(o[a ? a - 1 : a + 1].first);
      api.removeLayer(l);
      return true;
    });
    return true;
  }
  if (q == "tira" && l->isGroup()) {
    int de = comeco(o, a);
    if (a - de + 1 >= n) return true;
    muda("Excluir grupo", [&](doc::Sprite*, Transaction&, DocumentApi& api) {
      e->setLayer(o[de ? de - 1 : a + 1].first);
      for (int i = a; i >= de; --i) api.removeLayer(o[i].first);
      return true;
    });
    return true;
  }
  if (q == "duplica") {
    int de = comeco(o, a);
    doc::Layer* nova = nullptr;
    muda("Duplicar camada", [&](doc::Sprite* s, Transaction&, DocumentApi& api) {
      doc::Layer* dep = l;
      for (int i = de; i <= a; ++i) {
        auto c = new doc::LayerImage(s);
        docAt()->copyLayerContent(o[i].first, docAt(), c);
        c->setBackground(false); c->setMovable(true);
        c->setLevel(o[i].second);
        if (i == a) c->setName(c->name() + " (cópia)");
        api.addLayer(s->folder(), c, dep);
        dep = nova = c;
      }
      return true;
    });
    if (nova) e->setLayer(nova);
    return true;
  }
  if (q == "leva" || q == "sobe" || q == "desce") {
    if (l->isBackground()) return true;
    int de = comeco(o, a), nv = o[a].second;
    Ordem r;
    auto soNivel = [&](int v) { r = o; for (int i = de; i <= a; ++i) r[i].second += v - nv; };
    if (q == "sobe") {
      int k = a + 1;
      if (k >= n) return true;
      if (o[k].second < nv) r = bloco(de, a, k + 1, o[k].second);
      else if (o[k].second > nv || o[k].first->isGroup()) soNivel(nv + 1);
      else r = bloco(de, a, k + 1, nv);
    }
    else if (q == "desce") {
      int k = de - 1;
      if (k < 0 || o[k].second < nv || o[k].first->isBackground()) { if (!nv) return true; soNivel(nv - 1); }
      else if (o[k].first->isGroup()) r = bloco(de, a, k, nv + 1);
      else r = bloco(de, a, k, nv);
    }
    else {
      if (!vale(b) || (b >= de && b <= a)) return true;
      auto z = o[b];
      if (z.first->isGroup()) r = bloco(de, a, b, z.second + 1);
      else if (b > a || z.first->isBackground()) r = bloco(de, a, b + 1, z.second);
      else r = bloco(de, a, b, z.second);
    }
    muda("Mover camada", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) { poeOrdem(s, tr, r); return true; });
    return true;
  }
  if (q == "recorte") {
    if (l->isBackground() || l->isGroup()) return true;
    muda("Recorte pela camada de baixo", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
      poeOrdem(s, tr, o, [&](SpriteSwap::Lay& x, doc::Layer* y) { if (y == l) x.flags = b ? x.flags | int(doc::LayerFlags::Clip) : x.flags & ~int(doc::LayerFlags::Clip); });
      return true;
    });
    return true;
  }
  if (q == "referencia") {
    muda("Camada de referência", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
      poeOrdem(s, tr, o, [&](SpriteSwap::Lay& x, doc::Layer* y) { if (y == l) x.flags = b ? x.flags | int(doc::LayerFlags::Reference) : x.flags & ~int(doc::LayerFlags::Reference); });
      return true;
    });
    return true;
  }
  auto im = static_cast<doc::LayerImage*>(l);
  if (q == "z") {                                          // ordem só neste quadro
    auto c = l->cel(b);
    if (!c) return true;
    muda("Ordem no quadro", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
      auto sw = std::make_shared<SpriteSwap>();
      sw->sprite = s->id();
      sw->keep(c->data());
      c->data()->setZIndex(std::max(-999, std::min(999, std::atoi(t.c_str()))));
      tr.execute(new cmd::SwapSprite(sw));
      return true;
    });
    return true;
  }
  if (q == "virarBlocos" || q == "virarImagem") {
    auto p = numeros(t);
    muda(q == "virarBlocos" ? "Virar camada de blocos" : "Virar camada comum", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
      auto sw = std::make_shared<SpriteSwap>();
      sw->sprite = s->id();
      int id = -1;
      if (q == "virarBlocos") {
        if (p.size() < 2 || l->isGroup() || l->isBackground() || l->isTilemap()) return false;
        auto x = copiaExtra(s);
        auto c = std::make_shared<doc::Tileset>();
        id = 0;
        for (auto& y : x->sets) id = std::max(id, y->id + 1);
        c->id = id;
        c->name = l->name();
        c->tw = std::max(1, std::min(1024, p[0]));
        c->th = std::max(1, std::min(1024, p[1]));
        if (p.size() > 2 && p[2]) c->flags |= 8 | 16 | 32;
        c->tiles.push_back(empty_tile(*c, s->pixelFormat(), s->transparentColor()));
        x->sets.push_back(c);
        sw->extra = x;
        Preferences::instance().document(docAt()).grid.bounds(gfx::Rect(0, 0, c->tw, c->th));
      }
      for (auto it = im->getCelBegin(); it != im->getCelEnd(); ++it) {
        auto d = (*it)->data();
        sw->cels.push_back({ d->id(), d->imageRef(), d->position(), nullptr, d->zIndex(), d->opacity() });
      }
      for (auto& x : o)
        sw->layers.push_back({ x.first->id(), int(x.first == l ? (id < 0 ? doc::LayerKind::Image : doc::LayerKind::Tilemap) : x.first->kind()),
                               x.second, x.first == l ? id : x.first->tileset(), int(x.first->flags()) });
      sw->swap();
      tr.execute(new cmd::SwapSprite(sw));
      return true;
    });
    return true;
  }
  return false;
}

/* ---------- blocos ---------- */
static doc::LayerImage* camBlocos() {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  auto l = e ? e->layer() : nullptr;
  return l && l->isTilemap() && e->sprite()->extra()->set(l->tileset()) ? static_cast<doc::LayerImage*>(l) : nullptr;
}
static int resto(int a, int b) { a %= b; return a < 0 ? a + b : a; }
static int divb(int a, int b) { return (a - resto(a, b)) / b; }
static gfx::Point origem(doc::LayerImage* l, doc::frame_t f, const doc::Tileset& s) {
  auto c = l->cel(f);
  auto g = c ? c->data()->grid() : nullptr;
  return g ? gfx::Point(resto(g->pos.x, s.tw), resto(g->pos.y, s.th)) : gfx::Point(0, 0);
}
static uint32_t blocoEm(doc::LayerImage* l, doc::frame_t f, const doc::Tileset& s, int cx, int cy) {
  auto c = l->cel(f);
  auto g = c ? c->data()->grid() : nullptr;
  if (!g) return 0;
  return g->at(cx - divb(g->pos.x, s.tw), cy - divb(g->pos.y, s.th));
}
typedef std::map<std::pair<int, int>, uint32_t> Casas;
static void poeCasas(doc::Sprite* s, doc::LayerImage* l, doc::frame_t f, const Casas& m) {
  auto c = l->cel(f);
  auto set = s->extra()->set(l->tileset());
  auto g0 = c->data()->grid();
  auto g = std::make_shared<doc::TileGrid>();
  int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = x1;
  if (g0) { x0 = divb(g0->pos.x, set->tw); y0 = divb(g0->pos.y, set->th); x1 = x0 + g0->w - 1; y1 = y0 + g0->h - 1; }
  for (auto& k : m) { x0 = std::min(x0, k.first.first); x1 = std::max(x1, k.first.first); y0 = std::min(y0, k.first.second); y1 = std::max(y1, k.first.second); }
  auto og = origem(l, f, *set);
  g->w = x1 - x0 + 1; g->h = y1 - y0 + 1;
  g->pos = gfx::Point(og.x + x0 * set->tw, og.y + y0 * set->th);
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x) {
      auto k = m.find({ x, y });
      uint32_t v = k != m.end() ? k->second : blocoEm(l, f, *set, x, y);
      if ((v & doc::kTileId) >= set->tiles.size() || !(v & doc::kTileId)) v = 0;
      g->t.push_back(v);
    }
  auto im = render_tile_grid(*g, *set, s->pixelFormat(), s->transparentColor());
  g->image = im->id();
  g->version = im->version();
  c->data()->setImage(im);
  c->data()->setPosition(g->pos);
  c->data()->setGrid(g);
}
struct Traco { std::unique_ptr<Transaction> tr; SpriteSwapRef sw; app::Document* d; doc::LayerImage* l; doc::frame_t f; };
static std::unique_ptr<Traco> traco;
static void tracoFim(bool vale) {
  if (!traco) return;
  auto d = traco->d;
  try {
    traco->tr->execute(new cmd::SwapSprite(traco->sw));
    if (vale) traco->tr->commit();
  } catch (...) { }
  traco.reset();
  update_screen_for_document(d);
}
static bool tracoComeca(doc::LayerImage* l) {
  auto ctx = UIContext::instance();
  auto s = l->sprite();
  if (!l->isEditable() || !l->isVisible()) return false;
  tracoFim(true);
  auto t = std::make_unique<Traco>();
  t->d = docAt(); t->l = l; t->f = ctx->activeEditor()->frame();
  t->tr.reset(new Transaction(ctx, "Colocar blocos", ModifyDocument));
  auto set = s->extra()->set(l->tileset());
  if (!l->cel(t->f)) {
    auto g = std::make_shared<doc::TileGrid>();
    g->w = g->h = 1; g->t.push_back(0);
    auto im = render_tile_grid(*g, *set, s->pixelFormat(), s->transparentColor());
    auto c = std::make_shared<doc::Cel>(t->f, im);
    g->image = im->id(); g->version = im->version();
    c->data()->setGrid(g);
    t->tr->execute(new cmd::AddCel(l, c));
  }
  t->sw = std::make_shared<SpriteSwap>();
  t->sw->sprite = s->id();
  t->sw->keep(l->cel(t->f)->data());
  traco = std::move(t);
  return true;
}
// Troca os números dos blocos em todo lugar que usa o conjunto. novo[i] = número novo (0 = some).
static void renumera(doc::Sprite* s, Transaction& tr, int id, std::shared_ptr<doc::Tileset> set, const std::vector<int>& novo) {
  auto x = copiaExtra(s);
  for (auto& y : x->sets) if (y->id == id) y = set;
  poeExtra(s, tr, x);
  auto sw = std::make_shared<SpriteSwap>();
  sw->sprite = s->id();
  std::set<doc::CelData*> visto;
  for (auto l : s->folder()->getLayersList()) {
    if (!l->isTilemap() || l->tileset() != id) continue;
    auto li = static_cast<doc::LayerImage*>(l);
    for (auto it = li->getCelBegin(); it != li->getCelEnd(); ++it) {
      auto d = (*it)->data();
      if (!d->grid() || !visto.insert(d).second) continue;
      auto g = std::make_shared<doc::TileGrid>(*d->grid());
      for (auto& v : g->t) {
        int k = int(v & doc::kTileId), m = k < int(novo.size()) ? novo[k] : 0;
        v = m ? uint32_t(m) | (v & ~doc::kTileId) : 0;
      }
      auto im = render_tile_grid(*g, *set, s->pixelFormat(), s->transparentColor());
      g->image = im->id(); g->version = im->version();
      sw->keep(d);
      d->setImage(im); d->setGrid(g);
    }
  }
  tr.execute(new cmd::SwapSprite(sw));
}
static std::vector<int> usosDe(doc::Sprite* s, int id) {
  auto set = s->extra()->set(id);
  std::vector<int> u(set ? set->tiles.size() : 0);
  for (auto l : s->folder()->getLayersList()) {
    if (!l->isTilemap() || l->tileset() != id) continue;
    auto li = static_cast<doc::LayerImage*>(l);
    for (auto it = li->getCelBegin(); it != li->getCelEnd(); ++it)
      if (auto g = (*it)->data()->grid()) for (auto v : g->t) if ((v & doc::kTileId) < u.size()) ++u[v & doc::kTileId];
  }
  return u;
}
static bool acaoBloco(const std::string& q, int a, int b, const std::string& t) {
  if (q == "modoBlocos") { tile_mode = TileMode(std::max(0, std::min(2, a))); return true; }
  auto l = camBlocos();
  if (!l) return false;
  auto s0 = l->sprite();
  int id = l->tileset();
  auto velho = s0->extra()->set(id);
  int n = int(velho->tiles.size());
  auto set = std::make_shared<doc::Tileset>(*velho);
  set->tileData.resize(n);
  auto guarda = [&](const char* nome) {
    muda(nome, [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
      auto x = copiaExtra(s);
      for (auto& y : x->sets) if (y->id == id) y = set;
      poeExtra(s, tr, x);
      return true;
    });
  };
  if (q == "blocoNovo" || q == "blocoDupl") {
    set->tiles.push_back(q == "blocoNovo" || a < 1 || a >= n ? empty_tile(*set, s0->pixelFormat(), s0->transparentColor()) : doc::ImageRef(doc::Image::createCopy(velho->tiles[a].get())));
    set->tiles.back()->setMaskColor(s0->transparentColor());
    set->tileData.emplace_back();
    guarda("Bloco novo");
  }
  else if (q == "blocoTira" || q == "blocoLimpa" || q == "blocoLeva") {
    std::vector<int> ordem, novo(n, 0);
    if (q == "blocoLeva") {
      if (a < 1 || a >= n || b < 1 || b >= n || a == b) return true;
      for (int i = 0; i < n; ++i) ordem.push_back(i);
      ordem.erase(ordem.begin() + a);
      ordem.insert(ordem.begin() + b, a);
    }
    else {
      auto u = usosDe(s0, id);
      for (int i = 0; i < n; ++i) if (!i || (q == "blocoTira" ? i != a : u[i] > 0)) ordem.push_back(i);
      if (int(ordem.size()) == n) return true;
    }
    set->tiles.clear(); set->tileData.clear();
    for (size_t i = 0; i < ordem.size(); ++i) {
      novo[ordem[i]] = int(i);
      set->tiles.push_back(velho->tiles[ordem[i]]);
      set->tileData.push_back(ordem[i] < int(velho->tileData.size()) ? velho->tileData[ordem[i]] : doc::UserData());
    }
    muda(q == "blocoLeva" ? "Mudar ordem dos blocos" : "Excluir blocos", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) { renumera(s, tr, id, set, novo); return true; });
  }
  else if (q == "conjunto") {                              // nome, número do primeiro, reconhecer virados
    auto p = corta(t, '\t');
    if (p.size() < 3) return true;
    set->name = p[0]; set->base = std::atoi(p[1].c_str());
    set->flags = (set->flags & ~56u) | (p[2] == "1" ? 56u : 0u);
    guarda("Conjunto de blocos");
  }
  else return false;
  return true;
}

/* ---------- fatias ---------- */
static bool acaoFatia(const std::string& q, int a, int b, const std::string& t) {
  if (q != "fatiaNova" && q != "fatiaMuda" && q != "fatiaTira" && q != "fatiaGrade") return false;
  muda("Fatias", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
    auto x = copiaExtra(s);
    int id = 0;
    for (auto& f : x->slices) id = std::max(id, f.id);
    auto p = corta(t, '\t');                               // nome, tipo, chave nova, x,y,l,a,cx,cy,cl,ca,px,py
    if (q == "fatiaGrade") {
      auto v = numeros(p.back());
      if (v.size() < 2 || v[0] < 1 || v[1] < 1) return false;
      int k = 0;
      for (int y = 0; y + v[1] <= s->height(); y += v[1])
        for (int w = 0; w + v[0] <= s->width(); w += v[0]) {
          if (++k > 2000) return false;
          doc::Slice f; f.id = ++id; f.name = p[0] + " " + std::to_string(k);
          doc::SliceKey c; c.x = w; c.y = y; c.w = v[0]; c.h = v[1];
          f.keys.push_back(c); x->slices.push_back(f);
        }
      poeExtra(s, tr, x);
      return true;
    }
    if (q == "fatiaTira") x->slices.erase(std::remove_if(x->slices.begin(), x->slices.end(), [&](const doc::Slice& f) { return f.id == a; }), x->slices.end());
    else {
      auto v = numeros(p.back());
      if (p.size() < 4 || v.size() < 10) return false;
      doc::SliceKey k;
      k.x = v[0]; k.y = v[1]; k.w = std::max(1, v[2]); k.h = std::max(1, v[3]);
      k.cx = v[4]; k.cy = v[5]; k.cw = v[6]; k.ch = v[7]; k.px = v[8]; k.py = v[9];
      doc::Slice* f = nullptr;
      if (q == "fatiaNova") { x->slices.emplace_back(); f = &x->slices.back(); f->id = id + 1; f->keys.push_back(k); }
      else {
        for (auto& y : x->slices) if (y.id == a) f = &y;
        if (!f) return false;
        doc::SliceKey* at = nullptr;
        for (auto& y : f->keys) if (y.frame <= b) at = &y;
        if (p[2] == "1" && (!at || at->frame != b)) {
          k.frame = b; f->keys.push_back(k);
          std::sort(f->keys.begin(), f->keys.end(), [](const doc::SliceKey& m, const doc::SliceKey& n) { return m.frame < n.frame; });
        }
        else if (at) { k.frame = at->frame; *at = k; }
        else f->keys.insert(f->keys.begin(), k);
      }
      f->name = p[0]; f->flags = std::atoi(p[1].c_str()) & 3;
    }
    poeExtra(s, tr, x);
    return true;
  });
  return true;
}

/* ---------- filtros com prévia ---------- */
static SpriteSwapRef filtroAntes;
static app::Document* filtroDoc = nullptr;
static int grampo(double v) { return v < 0 ? 0 : v > 255 ? 255 : int(v + .5); }
static doc::color_t matiz(doc::color_t c, const std::vector<int>& p) {
  double r = doc::rgba_getr(c) / 255., g = doc::rgba_getg(c) / 255., b = doc::rgba_getb(c) / 255.;
  double M = std::max({ r, g, b }), m = std::min({ r, g, b }), d = M - m, l = (M + m) / 2, h = 0, s = 0;
  if (d > 0) {
    s = d / (1 - std::fabs(2 * l - 1));
    h = M == r ? std::fmod((g - b) / d + 6, 6) : M == g ? (b - r) / d + 2 : (r - g) / d + 4;
  }
  h = std::fmod(h + p[0] / 60. + 12, 6);
  s = std::max(0., std::min(1., p[1] >= 0 ? s + (d > 0 ? (1 - s) * p[1] / 100. : 0) : s * (1 + p[1] / 100.)));
  l = p[2] >= 0 ? l + (1 - l) * p[2] / 100. : l * (1 + p[2] / 100.);
  double C = (1 - std::fabs(2 * l - 1)) * s, X = C * (1 - std::fabs(std::fmod(h, 2) - 1)), z = l - C / 2;
  double q[6][3] = { { C, X, 0 }, { X, C, 0 }, { 0, C, X }, { 0, X, C }, { X, 0, C }, { C, 0, X } };
  int i = std::min(5, int(h));
  return doc::rgba(grampo((q[i][0] + z) * 255), grampo((q[i][1] + z) * 255), grampo((q[i][2] + z) * 255), doc::rgba_geta(c));
}
static void filtroVolta() {
  if (!filtroAntes) return;
  filtroAntes->swap();
  filtroAntes.reset();
  if (filtroDoc) update_screen_for_document(filtroDoc);
}
// onde: 0 este quadro da camada, 1 a camada inteira, 2 todas as camadas deste quadro, 3 tudo
static int grampoA(int v, int n) { return v < 0 ? 0 : v >= n ? n - 1 : v; }
static void filtroAplica(const std::string& nome, const std::vector<int>& p, int onde) {
  auto e = UIContext::instance()->activeEditor();
  auto d = docAt();
  if (!e || !d || !d->sprite() || !e->layer()) return;
  auto s = d->sprite();
  auto sw = std::make_shared<SpriteSwap>();
  sw->sprite = s->id();
  auto fmt = s->pixelFormat();
  auto mask = d->isMaskVisible() ? d->mask() : nullptr;
  std::set<doc::CelData*> visto;
  for (auto l : s->folder()->getLayersList()) {
    if ((onde < 2 && l != e->layer()) || !l->isEditable() || !l->isVisible()) continue;
    for (doc::frame_t f = 0; f < s->totalFrames(); ++f) {
      if (!(onde & 1) && f != e->frame()) continue;
      auto c = l->cel(f);
      if (!c || !visto.insert(c->data()).second) continue;
      auto pal = s->palette(f);
      auto im = c->image();
      auto pos = c->position();
      auto le = [&](const doc::Image* i, int x, int y) -> doc::color_t {      // sempre RGBA
        if (x < 0 || y < 0 || x >= i->width() || y >= i->height()) return 0;
        auto q = i->getPixel(x, y);
        if (fmt == doc::IMAGE_GRAYSCALE) return doc::rgba(doc::graya_getv(q), doc::graya_getv(q), doc::graya_getv(q), doc::graya_geta(q));
        if (fmt == doc::IMAGE_INDEXED) return !l->isBackground() && q == i->maskColor() ? 0 : pal->getEntry(q);
        return q;
      };
      auto grava = [&](doc::color_t q) -> doc::color_t {
        if (fmt == doc::IMAGE_GRAYSCALE) return doc::graya(doc::rgba_luma(q), doc::rgba_geta(q));
        if (fmt == doc::IMAGE_INDEXED) return doc::rgba_geta(q) < 128 ? im->maskColor() : pal->findBestfit(doc::rgba_getr(q), doc::rgba_getg(q), doc::rgba_getb(q), 255, l->isBackground() ? -1 : int(im->maskColor()));
        return q;
      };
      auto pode = [&](int x, int y) { return !mask || mask->containsPoint(x, y); };
      doc::ImageRef novo;
      gfx::Point onde2 = pos;
      if (nome == "contorno") {                              // r,g,b,a, dentro, com cantos
        // p[5]: 0 cruz, 1 todos os lados, ou 2 | direções << 2 (bit (j+1)*3+(i+1)). p[6]: espessura
        int dirs = p[5] == 0 ? 0b010101010 : p[5] == 1 ? 0b111101111 : p[5] >> 2, grosso = std::max(1, std::min(16, p[6]));
        gfx::Rect r = p[4] ? c->bounds() : c->bounds().enlarge(grosso).createIntersection(s->bounds()).createUnion(c->bounds());
        novo.reset(doc::Image::create(fmt, r.w, r.h));
        novo->setMaskColor(im->maskColor());
        doc::clear_image(novo.get(), fmt == doc::IMAGE_INDEXED ? im->maskColor() : 0);
        doc::copy_image(novo.get(), im, pos.x - r.x, pos.y - r.y);
        auto cor = grava(doc::rgba(p[0], p[1], p[2], p[3]));
        std::vector<uint8_t> tem(size_t(r.w) * r.h), prox;
        for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) tem[size_t(y) * r.w + x] = doc::rgba_geta(le(im, x + r.x - pos.x, y + r.y - pos.y)) > 0;
        const uint8_t dentro = p[4] ? 1 : 0;
        for (int g = 0; g < grosso; ++g) {
          prox = tem;
          for (int y = 0; y < r.h; ++y)
            for (int x = 0; x < r.w; ++x) {
              if (tem[size_t(y) * r.w + x] != dentro || !pode(x + r.x, y + r.y)) continue;
              bool viz = false;
              for (int j = -1; j <= 1 && !viz; ++j)
                for (int i = -1; i <= 1; ++i) {
                  if ((!i && !j) || !(dirs >> ((j + 1) * 3 + i + 1) & 1)) continue;
                  int u = dentro ? x + i : x - i, v = dentro ? y + j : y - j;          // o traço vai para a direção marcada
                  bool q = u >= 0 && v >= 0 && u < r.w && v < r.h && tem[size_t(v) * r.w + u];
                  if (q != (dentro != 0)) viz = true;
                }
              if (viz) { novo->putPixel(x, y, cor); prox[size_t(y) * r.w + x] = !dentro; }
            }
          tem.swap(prox);
        }
        onde2 = r.origin();
      }
      else if (nome == "matriz") {                           // w,h,cx,cy,div*256,bias,canais, e os números*256
        if (p.size() < 8 || int(p.size()) < 7 + p[0] * p[1]) return;
        novo.reset(doc::Image::createCopy(im));
        for (int y = 0; y < im->height(); ++y)
          for (int x = 0; x < im->width(); ++x) {
            if (!pode(x + pos.x, y + pos.y)) continue;
            auto q = le(im, x, y);
            double R = 0, G = 0, B = 0, A = 0, div = p[4];
            for (int j = 0, k = 7; j < p[1]; ++j)
              for (int i = 0; i < p[0]; ++i, ++k) {
                if (!p[k]) continue;
                auto z = le(im, grampoA(x + i - p[2], im->width()), grampoA(y + j - p[3], im->height()));
                if (!doc::rgba_geta(z)) div -= p[k];
                else { R += doc::rgba_getr(z) * p[k]; G += doc::rgba_getg(z) * p[k]; B += doc::rgba_getb(z) * p[k]; A += doc::rgba_geta(z) * p[k]; }
              }
            double da = p[4];
            auto h = [&](double v, double d) { return grampo(v / d + p[5]); };
            int al = (p[6] & 8) && da ? h(A, da) : doc::rgba_geta(q);
            if (!al || !div) { if (!al && doc::rgba_geta(q)) novo->putPixel(x, y, grava(0)); continue; }
            auto z = doc::rgba(p[6] & 1 ? h(R, div) : doc::rgba_getr(q), p[6] & 2 ? h(G, div) : doc::rgba_getg(q), p[6] & 4 ? h(B, div) : doc::rgba_getb(q), al);
            if (z != q) novo->putPixel(x, y, grava(z));
          }
      }
      else {
        int lut[4][256];
        if (nome == "curva") {                               // canais, quantos pontos, x,y,x,y...
          std::vector<std::pair<int, int>> pt;
          for (int i = 0; i < p[1] && size_t(3 + i * 2) < p.size(); ++i) pt.push_back({ p[2 + i * 2], p[3 + i * 2] });
          std::sort(pt.begin(), pt.end());
          for (int v = 0; v < 256; ++v) {
            int r = v;
            if (!pt.empty()) {
              if (v <= pt.front().first) r = pt.front().second;
              else if (v >= pt.back().first) r = pt.back().second;
              else for (size_t i = 1; i < pt.size(); ++i) if (v <= pt[i].first) {
                int x0 = pt[i - 1].first, x1 = pt[i].first;
                r = x1 == x0 ? pt[i].second : pt[i - 1].second + (pt[i].second - pt[i - 1].second) * (v - x0) / (x1 - x0);
                break;
              }
            }
            for (int c = 0; c < 4; ++c) lut[c][v] = p[0] & (1 << c) ? grampo(r) : v;
          }
        }
        novo.reset(doc::Image::createCopy(im));
        for (int y = 0; y < im->height(); ++y)
          for (int x = 0; x < im->width(); ++x) {
            if (!pode(x + pos.x, y + pos.y)) continue;
            auto q = le(im, x, y);
            if (!doc::rgba_geta(q)) continue;
            int R = doc::rgba_getr(q), G = doc::rgba_getg(q), B = doc::rgba_getb(q), A = doc::rgba_geta(q);
            auto z = q;
            if (nome == "matiz") z = matiz(q, p);
            else if (nome == "brilho") {                     // brilho e contraste, de -100 a 100
              double k = p[1] >= 0 ? 1 + p[1] / 25. : 1 + p[1] / 100., b = p[0] * 2.55;
              auto h = [&](int v) { return grampo((v - 127.5) * k + 127.5 + b); };
              z = doc::rgba(h(R), h(G), h(B), A);
            }
            else if (nome == "inverte") z = doc::rgba(255 - R, 255 - G, 255 - B, A);
            else if (nome == "troca") {                      // de r,g,b para r,g,b, tolerância
              if (std::max({ std::abs(R - p[0]), std::abs(G - p[1]), std::abs(B - p[2]) }) > p[6]) continue;
              z = doc::rgba(p[3], p[4], p[5], A);
            }
            else if (nome == "curva") z = doc::rgba(lut[0][R], lut[1][G], lut[2][B], lut[3][A]);
            else if (nome == "ruido") {                      // largura e altura da vizinhança; o vazio não conta
              std::vector<int> v[3];
              for (int j = -(p[1] / 2); j < p[1] - p[1] / 2; ++j)
                for (int i = -(p[0] / 2); i < p[0] - p[0] / 2; ++i) {
                  auto n = le(im, x + i, y + j);
                  if (doc::rgba_geta(n)) { v[0].push_back(doc::rgba_getr(n)); v[1].push_back(doc::rgba_getg(n)); v[2].push_back(doc::rgba_getb(n)); }
                }
              for (auto& k : v) std::nth_element(k.begin(), k.begin() + k.size() / 2, k.end());
              z = doc::rgba(v[0][v[0].size() / 2], v[1][v[1].size() / 2], v[2][v[2].size() / 2], A);
            }
            if (z != q) novo->putPixel(x, y, grava(z));
          }
      }
      sw->keep(c->data());
      c->data()->setImage(novo);
      c->data()->setPosition(onde2);
    }
  }
  filtroAntes = sw;
  filtroDoc = d;
  update_screen_for_document(d);
}

/* ---------- exportação ---------- */
static bool gravaImagem(const std::string& arq, doc::Image* im) {
  std::unique_ptr<doc::Sprite> s(new doc::Sprite(doc::IMAGE_RGB, im->width(), im->height(), 256));
  auto l = new doc::LayerImage(s.get());
  s->folder()->addLayer(l);
  l->addCel(std::make_shared<doc::Cel>(0, doc::ImageRef(doc::Image::createCopy(im))));
  std::unique_ptr<app::Document> d(new app::Document(s.get()));
  s.release();
  try {
    std::unique_ptr<FileOp> f(FileOp::createSaveDocumentOperation(UIContext::instance(), d.get(), arq.c_str(), ""));
    if (!f) return false;
    f->operate(); f->done();
    return !f->hasError();
  } catch (const std::exception&) { return false; }
}
static doc::color_t rgbaDe(doc::Sprite* s, const doc::Image* im, int x, int y) {
  auto q = im->getPixel(x, y);
  if (im->pixelFormat() == doc::IMAGE_GRAYSCALE) return doc::rgba(doc::graya_getv(q), doc::graya_getv(q), doc::graya_getv(q), doc::graya_geta(q));
  if (im->pixelFormat() == doc::IMAGE_INDEXED) return q == im->maskColor() ? 0 : s->palette(0)->getEntry(q);
  return q;
}

static app::Color corDe(const std::string& c);
extern "C" {
// Blocos da camada atual, ou null.
EMSCRIPTEN_KEEPALIVE const char* ponte_blocos() {
  auto l = camBlocos();
  if (!l) return da("null");
  auto s = l->sprite();
  auto c = s->extra()->set(l->tileset());
  unsigned h = 5381;
  for (auto& t : c->tiles) h = h * 33 + t->id() * 31 + t->version();
  std::string o = "{\"id\":" + std::to_string(c->id) + ",\"tw\":" + std::to_string(c->tw) + ",\"th\":" + std::to_string(c->th) +
    ",\"n\":" + std::to_string(c->tiles.size()) + ",\"base\":" + std::to_string(c->base) + ",\"vira\":" + std::to_string(int((c->flags & 56) != 0)) +
    ",\"modo\":" + std::to_string(int(tile_mode)) + ",\"ver\":" + std::to_string(h) + ",\"ed\":" + std::to_string(int(l->isEditable() && l->isVisible())) + ",\"nome\":";
  aspas(o, c->name);
  o += ",\"usos\":[";
  auto u = usosDe(s, c->id);
  for (size_t i = 0; i < u.size(); ++i) { if (i) o += ','; o += std::to_string(u[i]); }
  o += "]}";
  return da(o);
}
EMSCRIPTEN_KEEPALIVE const char* ponte_conjuntos() {        // todos os conjuntos do desenho
  auto d = docAt();
  std::string o = "[";
  if (d && d->sprite())
    for (auto& c : d->sprite()->extra()->sets) {
      if (o.size() > 1) o += ',';
      o += "{\"id\":" + std::to_string(c->id) + ",\"tw\":" + std::to_string(c->tw) + ",\"th\":" + std::to_string(c->th) + ",\"n\":" + std::to_string(c->tiles.size()) + ",\"nome\":";
      aspas(o, c->name);
      o += '}';
    }
  return da(o + "]");
}
// Todos os blocos em RGBA, um embaixo do outro.
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_blocos_px() {
  static std::vector<uint8_t> px;
  px.clear();
  auto l = camBlocos();
  if (!l) return px.data();
  auto s = l->sprite();
  auto c = s->extra()->set(l->tileset());
  px.reserve(c->tiles.size() * c->tw * c->th * 4 + 4);
  for (auto& t : c->tiles)
    for (int y = 0; y < c->th; ++y)
      for (int x = 0; x < c->tw; ++x) {
        auto q = rgbaDe(s, t.get(), x, y);
        px.push_back(doc::rgba_getr(q)); px.push_back(doc::rgba_getg(q)); px.push_back(doc::rgba_getb(q)); px.push_back(doc::rgba_geta(q));
      }
  return px.data();
}
// Casa embaixo do ponto da tela: [coluna, linha, bloco, dentro do desenho]
EMSCRIPTEN_KEEPALIVE const char* ponte_casa(int x, int y) {
  auto l = camBlocos();
  if (!l) return da("null");
  auto e = UIContext::instance()->activeEditor();
  auto c = l->sprite()->extra()->set(l->tileset());
  auto p = e->screenToEditor(gfx::Point(x, y));
  auto og = origem(l, e->frame(), *c);
  int cx = divb(p.x - og.x, c->tw), cy = divb(p.y - og.y, c->th);
  char b[80];
  snprintf(b, sizeof b, "[%d,%d,%u,%d]", cx, cy, blocoEm(l, e->frame(), *c, cx, cy), int(l->sprite()->bounds().contains(p)));
  return da(b);
}
// Colocar blocos com o dedo. fase: 0 começa, 1 continua, 2 termina, 3 desiste. casas: "x,y,bloco;..."
EMSCRIPTEN_KEEPALIVE void ponte_traco(int fase, const char* casas) {
  std::string t = casas ? casas : "";
  depois([fase, t] {
    if (fase == 0) { auto l = camBlocos(); if (!l || !tracoComeca(l)) return; }
    if (!traco) return;
    if (!t.empty()) {
      Casas m;
      for (auto& x : corta(t, ';')) {
        auto v = corta(x, ',');
        if (v.size() == 3) m[{ std::atoi(v[0].c_str()), std::atoi(v[1].c_str()) }] = uint32_t(std::strtoul(v[2].c_str(), nullptr, 10));
      }
      if (!m.empty()) { poeCasas(traco->l->sprite(), traco->l, traco->f, m); update_screen_for_document(traco->d); }
    }
    if (fase >= 2) tracoFim(fase == 2);
  });
}
EMSCRIPTEN_KEEPALIVE void ponte_balde(int cx, int cy, unsigned bloco) {
  depois([=] {
    auto l = camBlocos();
    if (!l) return;
    auto s = l->sprite();
    auto c = s->extra()->set(l->tileset());
    auto f = UIContext::instance()->activeEditor()->frame();
    auto og = origem(l, f, *c);
    int x0 = divb(-og.x, c->tw), y0 = divb(-og.y, c->th), x1 = divb(s->width() - 1 - og.x, c->tw), y1 = divb(s->height() - 1 - og.y, c->th);
    if (cx < x0 || cy < y0 || cx > x1 || cy > y1) return;
    uint32_t de = blocoEm(l, f, *c, cx, cy);
    if (de == bloco) return;
    Casas m;
    std::vector<std::pair<int, int>> fila(1, { cx, cy });
    while (!fila.empty()) {
      auto p = fila.back(); fila.pop_back();
      if (p.first < x0 || p.second < y0 || p.first > x1 || p.second > y1 || m.count(p) || blocoEm(l, f, *c, p.first, p.second) != de) continue;
      m[p] = bloco;
      fila.push_back({ p.first + 1, p.second }); fila.push_back({ p.first - 1, p.second });
      fila.push_back({ p.first, p.second + 1 }); fila.push_back({ p.first, p.second - 1 });
    }
    if (!tracoComeca(l)) return;
    poeCasas(s, l, f, m);
    tracoFim(true);
  });
}
// Traz um conjunto de blocos de uma imagem para uma camada de blocos nova.
EMSCRIPTEN_KEEPALIVE void ponte_blocos_importa(const char* arq, int tw, int th, const char* nome, int pedido) {
  std::string a = arq, nm = nome;
  depois([=] {
    int ok = 0;
    auto s0 = docAt() ? docAt()->sprite() : nullptr;
    std::unique_ptr<app::Document> d;
    try { d.reset(load_document(nullptr, a.c_str())); } catch (...) { }
    if (s0 && d && d->sprite() && tw > 0 && th > 0) {
      auto z = d->sprite();
      doc::ImageRef im(doc::Image::create(z->pixelFormat(), z->width(), z->height()));
      doc::clear_image(im.get(), z->pixelFormat() == doc::IMAGE_INDEXED ? z->transparentColor() : 0);
      im->setMaskColor(z->transparentColor());
      render::Render().renderSprite(im.get(), z, 0);
      auto c = std::make_shared<doc::Tileset>();
      c->tw = tw; c->th = th; c->name = nm; c->id = 0;
      for (auto& y : s0->extra()->sets) c->id = std::max(c->id, y->id + 1);
      c->tiles.push_back(empty_tile(*c, s0->pixelFormat(), s0->transparentColor()));
      for (int y = 0; y + th <= im->height() && c->tiles.size() < 16384; y += th)
        for (int x = 0; x + tw <= im->width(); x += tw) {
          doc::ImageRef t(doc::Image::create(doc::IMAGE_RGB, tw, th));
          bool cheio = false;
          for (int v = 0; v < th; ++v)
            for (int u = 0; u < tw; ++u) { auto q = rgbaDe(z, im.get(), x + u, y + v); if (doc::rgba_geta(q)) cheio = true; else q = 0; t->putPixel(u, v, q); }
          if (!cheio) continue;
          if (s0->pixelFormat() != doc::IMAGE_RGB) t.reset(render::convert_pixel_format(t.get(), nullptr, s0->pixelFormat(), doc::DitheringMethod::NONE, s0->rgbMap(0), s0->palette(0), false, s0->transparentColor()));
          t->setMaskColor(s0->transparentColor());
          c->tiles.push_back(t);
        }
      if (c->tiles.size() > 1) {
        muda("Importar blocos", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {
          auto x = copiaExtra(s); x->sets.push_back(c); poeExtra(s, tr, x); return true;
        });
        acaoCamada("blocosNova", 0, 0, nm + "\t" + std::to_string(tw) + "\t" + std::to_string(th) + "\t" + std::to_string(c->id));
        ok = 1;
      }
    }
    if (d) d->close();
    EM_ASM({ Module.gravou($0, $1); }, pedido, ok);
  });
}
// Imagem de uma camada (camada >= 0) ou de um arquivo, em RGBA, para a janela de referência.
static struct { int w = 0, h = 0; std::vector<uint8_t> px; } FOTO2;
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_solta_px() { return FOTO2.px.data(); }
EMSCRIPTEN_KEEPALIVE int ponte_solta_l() { return FOTO2.w; }
EMSCRIPTEN_KEEPALIVE int ponte_solta_a() { return FOTO2.h; }
EMSCRIPTEN_KEEPALIVE void ponte_solta(int camada, const char* arq, int pedido) {
  std::string a = arq;
  depois([=] {
    FOTO2.w = FOTO2.h = 0;
    FOTO2.px.clear();
    auto poe = [](doc::Sprite* s, const doc::Image* im) {
      FOTO2.w = im->width(); FOTO2.h = im->height();
      FOTO2.px.reserve(size_t(FOTO2.w) * FOTO2.h * 4);
      for (int y = 0; y < FOTO2.h; ++y) for (int x = 0; x < FOTO2.w; ++x) {
        auto q = rgbaDe(s, im, x, y);
        for (int v : { doc::rgba_getr(q), doc::rgba_getg(q), doc::rgba_getb(q), doc::rgba_geta(q) }) FOTO2.px.push_back(uint8_t(v));
      }
    };
    if (camada >= 0 && docAt() && docAt()->sprite()) {
      auto s = docAt()->sprite();
      auto e = UIContext::instance()->activeEditor();
      std::vector<doc::Layer*> v;
      s->getLayersList(v);
      auto c = camada < int(v.size()) && v[camada]->isImage() && !v[camada]->isTilemap() ? v[camada]->cel(e->frame()) : nullptr;
      if (c && c->image()) poe(s, c->image());
    }
    else if (camada < 0) {
      std::unique_ptr<app::Document> d;
      try { d.reset(load_document(nullptr, a.c_str())); } catch (...) { }
      if (d && d->sprite()) {
        auto z = d->sprite();
        doc::ImageRef im(doc::Image::create(z->pixelFormat(), z->width(), z->height()));
        doc::clear_image(im.get(), z->pixelFormat() == doc::IMAGE_INDEXED ? z->transparentColor() : 0);
        im->setMaskColor(z->transparentColor());
        render::Render().renderSprite(im.get(), z, 0);
        poe(z, im.get());
      }
      if (d) d->close();
    }
    EM_ASM({ Module.gravou($0, $1); }, pedido, FOTO2.w > 0);
  });
}
// Uma imagem para olhar enquanto desenha, encaixada no desenho sem perder detalhe.
EMSCRIPTEN_KEEPALIVE void ponte_referencia(const char* arq, const char* nome, int pedido) {
  std::string a = arq, nm = nome;
  depois([=] {
    int ok = 0;
    std::unique_ptr<app::Document> d;
    try { d.reset(load_document(nullptr, a.c_str())); } catch (...) { }
    auto e = UIContext::instance()->activeEditor();
    auto at = e ? e->layer() : nullptr;
    if (docAt() && docAt()->sprite() && d && d->sprite()) {
      auto z = d->sprite();
      doc::Layer* nova = nullptr;
      muda("Imagem de referência", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
        doc::ImageRef im(doc::Image::create(z->pixelFormat(), z->width(), z->height()));
        doc::clear_image(im.get(), z->pixelFormat() == doc::IMAGE_INDEXED ? z->transparentColor() : 0);
        im->setMaskColor(z->transparentColor());
        render::Render().renderSprite(im.get(), z, 0);
        doc::ImageRef r(doc::Image::create(doc::IMAGE_RGB, im->width(), im->height()));
        for (int y = 0; y < im->height(); ++y) for (int x = 0; x < im->width(); ++x) r->putPixel(x, y, rgbaDe(z, im.get(), x, y));
        if (s->pixelFormat() != doc::IMAGE_RGB) r.reset(render::convert_pixel_format(r.get(), nullptr, s->pixelFormat(), doc::DitheringMethod::NONE, s->rgbMap(0), s->palette(0), false, s->transparentColor()));
        auto l = new doc::LayerImage(s);
        l->setName(nm);
        l->setFlags(doc::LayerFlags(int(l->flags()) | int(doc::LayerFlags::Reference)));
        l->setOpacity(128);
        double k = std::min(double(s->width()) / r->width(), double(s->height()) / r->height()), w = r->width() * k, h = r->height() * k;
        double x = (s->width() - w) / 2, y = (s->height() - h) / 2;
        doc::CelDataRef cd(new doc::CelData(r));
        cd->setPosition(int(std::floor(x)), int(std::floor(y)));
        cd->setPrecise({ uint32_t(int32_t(x * 65536)), uint32_t(int32_t(y * 65536)), uint32_t(w * 65536), uint32_t(h * 65536) });
        for (doc::frame_t f = 0; f < s->totalFrames(); ++f) l->addCel(std::make_shared<doc::Cel>(f, cd));
        api.addLayer(s->folder(), l, s->folder()->getLastLayer());
        nova = l;
        return true;
      });
      if (at) e->setLayer(at);
      ok = nova != nullptr;
    }
    if (d) d->close();
    EM_ASM({ Module.gravou($0, $1); }, pedido, ok);
  });
}
// Degradê, preencher e contornar a seleção.
// v: modo (0 reto, 1 redondo, 2 preenche, 3 contorna), x0,y0,x1,y1 em centésimos, cor A (4), cor B (4), trama (0 a 3), ligada, tolerância, opacidade
// Devolve a prévia em RGBA do tamanho do desenho, ou grava quando vale != 0.
static std::vector<uint8_t> pintaArea;
// Pixels prontos em RGBA do tamanho do desenho: modo 9 de pintaConta.
static std::vector<uint8_t> prontosPx;
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_bloco_px(int n) { prontosPx.assign(std::max(0, n), 0); return prontosPx.data(); }
static bool pintaConta(const std::vector<int>& p, bool nova, std::vector<doc::color_t>& out) {
  auto e = UIContext::instance()->activeEditor();
  auto d = docAt();
  if (!e || !d || !d->sprite() || p.size() < 17 || !e->layer() || !e->layer()->isImage() || e->layer()->isGroup() || e->layer()->isTilemap()) return false;
  auto s = d->sprite();
  int W = s->width(), H = s->height();
  if (p[0] == 9) {
    if (prontosPx.size() != size_t(W) * H * 4) return false;
    auto mask = d->isMaskVisible() ? d->mask() : nullptr;
    out.assign(size_t(W) * H, 0);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      auto q = &prontosPx[(size_t(y) * W + x) * 4];
      if (q[3] && (!mask || mask->containsPoint(x, y))) out[size_t(y) * W + x] = doc::rgba(q[0], q[1], q[2], q[3]);
    }
    return true;
  }
  auto c = e->layer()->cel(e->frame());
  auto le = [&](int x, int y) -> doc::color_t {
    if (!c || !c->image()) return 0;
    x -= c->x(); y -= c->y();
    if (x < 0 || y < 0 || x >= c->image()->width() || y >= c->image()->height()) return 0;
    auto q = rgbaDe(s, c->image(), x, y);
    return doc::rgba_geta(q) ? q : 0;
  };
  auto mask = d->isMaskVisible() ? d->mask() : nullptr;
  auto pode = [&](int x, int y) { return !mask || mask->containsPoint(x, y); };
  if (nova || pintaArea.size() != size_t(W) * H) {
    pintaArea.assign(size_t(W) * H, 0);
    int x0 = p[1] / 100, y0 = p[2] / 100;
    if (p[0] < 2 && p[14] && x0 >= 0 && y0 >= 0 && x0 < W && y0 < H) {
      auto de = le(x0, y0);
      auto igual = [&](doc::color_t q) {
        if (!doc::rgba_geta(q) || !doc::rgba_geta(de)) return !doc::rgba_geta(q) && !doc::rgba_geta(de);
        return std::max({ std::abs(int(doc::rgba_getr(q)) - doc::rgba_getr(de)), std::abs(int(doc::rgba_getg(q)) - doc::rgba_getg(de)), std::abs(int(doc::rgba_getb(q)) - doc::rgba_getb(de)), std::abs(int(doc::rgba_geta(q)) - doc::rgba_geta(de)) }) <= p[15];
      };
      std::vector<int> f;
      auto poe = [&](int x, int y) { if (x < 0 || y < 0 || x >= W || y >= H) return; int k = y * W + x; if (!pintaArea[k] && pode(x, y) && igual(le(x, y))) { pintaArea[k] = 1; f.push_back(k); } };
      poe(x0, y0);
      while (!f.empty()) { int k = f.back(); f.pop_back(); int x = k % W, y = k / W; poe(x - 1, y); poe(x + 1, y); poe(x, y - 1); poe(x, y + 1); }
    }
    else
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        pintaArea[size_t(y) * W + x] = pode(x, y) && (p[0] != 3 || !pode(x - 1, y) || !pode(x + 1, y) || !pode(x, y - 1) || !pode(x, y + 1) || !x || !y || x == W - 1 || y == H - 1);
  }
  int A[4] = { p[5], p[6], p[7], p[8] }, B[4] = { p[9], p[10], p[11], p[12] };
  if (!A[3]) std::copy(B, B + 3, A);
  if (!B[3]) std::copy(A, A + 3, B);
  double ax = p[1] / 100., ay = p[2] / 100., vx = p[3] / 100. - ax, vy = p[4] / 100. - ay, m = std::max(1e-6, vx * vx + vy * vy);
  int lado = p[13] ? 1 << p[13] : 0;
  auto bayer = [](int x, int y, int n) { int v = 0; for (int b = n >> 1, k = 0; b; b >>= 1, ++k) { int i = (x & b) != 0, j = (y & b) != 0; v |= ((i ^ j) << 1 | j) << (2 * k); } return v; };
  out.assign(size_t(W) * H, 0);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    if (!pintaArea[size_t(y) * W + x]) continue;
    double t = 0, X = x + .5 - ax, Y = y + .5 - ay;
    if (p[0] == 0) t = (X * vx + Y * vy) / m;
    else if (p[0] == 1) t = std::sqrt((X * X + Y * Y) / m);
    t = std::max(0., std::min(1., t));
    if (lado) t = t > (bayer(x, y, lado) + .5) / (lado * lado) ? 1 : 0;
    int q[4];
    for (int i = 0; i < 4; ++i) q[i] = int(std::lround(A[i] + (B[i] - A[i]) * t));
    out[size_t(y) * W + x] = doc::rgba(q[0], q[1], q[2], q[3] * p[16] / 255);
  }
  return true;
}
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_pinta(const char* v, int nova) {
  static std::vector<doc::color_t> o;
  if (!pronto() || !pintaConta(numeros(v), nova != 0, o)) return nullptr;
  FOTO2.px.resize(o.size() * 4);
  for (size_t i = 0, k = 0; i < o.size(); ++i) for (int c : { doc::rgba_getr(o[i]), doc::rgba_getg(o[i]), doc::rgba_getb(o[i]), doc::rgba_geta(o[i]) }) FOTO2.px[k++] = uint8_t(c);
  return FOTO2.px.data();
}
EMSCRIPTEN_KEEPALIVE void ponte_pinta_vale(const char* v, const char* nome) {
  auto p = numeros(v);
  std::string nm = nome;
  depois([=] {
    std::vector<doc::color_t> o;
    if (!pronto() || !pintaConta(p, true, o)) return;
    filtroVolta();
    auto e = UIContext::instance()->activeEditor();
    auto s = docAt()->sprite();
    auto l = static_cast<doc::LayerImage*>(e->layer());
    if (!l->isEditable() || l->isReference()) return;
    auto c = l->cel(e->frame());
    auto fmt = s->pixelFormat();
    auto r = c && c->image() ? c->bounds().createUnion(s->bounds()) : s->bounds();
    doc::ImageRef im(doc::Image::create(fmt, r.w, r.h));
    im->setMaskColor(s->transparentColor());
    doc::clear_image(im.get(), fmt == doc::IMAGE_INDEXED ? s->transparentColor() : 0);
    if (c && c->image()) doc::copy_image(im.get(), c->image(), c->x() - r.x, c->y() - r.y);
    auto pal = s->palette(e->frame());
    for (int y = 0; y < s->height(); ++y) for (int x = 0; x < s->width(); ++x) {
      auto q = o[size_t(y) * s->width() + x];
      if (!doc::rgba_geta(q)) continue;
      int u = x - r.x, w = y - r.y;
      auto z = doc::rgba_blender_normal(rgbaDe(s, im.get(), u, w), q, 255);
      if (fmt == doc::IMAGE_GRAYSCALE) z = doc::graya(doc::rgba_luma(z), doc::rgba_geta(z));
      else if (fmt == doc::IMAGE_INDEXED) z = doc::rgba_geta(z) < 128 ? s->transparentColor() : pal->findBestfit(doc::rgba_getr(z), doc::rgba_getg(z), doc::rgba_getb(z), 255, l->isBackground() ? -1 : int(s->transparentColor()));
      im->putPixel(u, w, z);
    }
    if (c && c->image()) {
      auto sw = std::make_shared<SpriteSwap>();
      sw->sprite = s->id();
      sw->keep(c->data());
      c->data()->setImage(im);
      c->data()->setPosition(r.origin());
      sw->swap();
      muda(nm.c_str(), [&](doc::Sprite*, Transaction& tr, DocumentApi&) { sw->swap(); tr.execute(new cmd::SwapSprite(sw)); return true; });
    }
    else muda(nm.c_str(), [&](doc::Sprite*, Transaction&, DocumentApi& api) { api.addCel(l, e->frame(), im); return true; });
  });
}
// Fatias do desenho, com o quadro em que cada mudança começa.
EMSCRIPTEN_KEEPALIVE const char* ponte_fatias() {
  auto d = docAt();
  std::string o = "[";
  if (d && d->sprite())
    for (auto& f : d->sprite()->extra()->slices) {
      if (o.size() > 1) o += ',';
      o += "{\"id\":" + std::to_string(f.id) + ",\"f\":" + std::to_string(f.flags) + ",\"n\":";
      aspas(o, f.name);
      o += ",\"k\":[";
      for (size_t i = 0; i < f.keys.size(); ++i) {
        auto& k = f.keys[i];
        if (i) o += ',';
        o += '[';
        for (int v : { k.frame, k.x, k.y, k.w, k.h, k.cx, k.cy, k.cw, k.ch, k.px, k.py }) { if (o.back() != '[') o += ','; o += std::to_string(v); }
        o += ']';
      }
      o += "]}";
    }
  return da(o + "]");
}
// Onde o desenho está na tela: [x, y, zoom] e a seleção [x, y, l, a] em pixels do desenho.
EMSCRIPTEN_KEEPALIVE void ponte_dedo(int tem) {  // sem dedo na tela, a prévia do pincel não fica no último toque
  app::shell_no_finger = !tem;
  if (tem) return;
  depois([] { auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr; if (e && e->brushPreview().onScreen()) e->brushPreview().hide(); });
}
EMSCRIPTEN_KEEPALIVE void ponte_refaz() {       // redesenha a tela inteira do zero
  if (pronto()) ui::Manager::getDefault()->invalidate();
}
EMSCRIPTEN_KEEPALIVE const char* ponte_lugar() {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  if (!e || !e->sprite()) return da("null");
  auto p = e->editorToScreen(gfx::Point(0, 0));
  auto m = e->document()->isMaskVisible() ? e->document()->mask()->bounds() : gfx::Rect(0, 0, 0, 0);
  char b[160];
  snprintf(b, sizeof b, "[%d,%d,%.5f,%d,%d,%d,%d]", p.x, p.y, e->zoom().scale(), m.x, m.y, m.w, m.h);
  return da(b);
}
// Põe a câmera: o canto do desenho em (x, y) da tela, com este zoom. Devolve o que ficou.
EMSCRIPTEN_KEEPALIVE const char* ponte_camera(double zoom, int x, int y) {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  if (!e || !e->sprite()) return da("null");
  auto z = zoomExato(zoom);
  if (z != e->zoom()) { e->setZoom(z); e->updateEditor(); }
  auto p = e->editorToScreen(gfx::Point(0, 0));
  e->setEditorScroll(ui::View::getView(e)->viewScroll() - gfx::Point(x - p.x, y - p.y));
  e->invalidate();
  shell_wake(30);
  EM_ASM({ if (Module.acorda) Module.acorda(); });
  return ponte_lugar();
}
// O quadro atual inteiro, em RGBA, para a câmera andar sem esperar o motor.
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_foto() {
  static std::vector<uint8_t> px;
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  auto s = e ? e->sprite() : nullptr;
  if (!s) return nullptr;
  doc::ImageRef im(doc::Image::create(doc::IMAGE_RGB, s->width(), s->height()));
  doc::clear_image(im.get(), 0);
  // No meio de um traço o motor só preenche os pedaços da camada que mostra: pede a camada inteira antes.
  docAt()->notifyExposeSpritePixels(s, gfx::Region(s->bounds()));
  render::Render r = e->renderEngine();                      // com o traço que ainda está no dedo
  r.setBgType(render::BgType::NONE);
  r.disableOnionskin();
  r.removeExtraImage();
  r.setReferences(true);
  r.renderSprite(im.get(), s, e->frame());
  px.resize(size_t(s->width()) * s->height() * 4);
  size_t o = 0;
  for (int y = 0; y < s->height(); ++y)
    for (int x = 0; x < s->width(); ++x) {
      auto q = im->getPixel(x, y);
      px[o++] = doc::rgba_getr(q); px[o++] = doc::rgba_getg(q); px[o++] = doc::rgba_getb(q); px[o++] = doc::rgba_geta(q);
    }
  return px.data();
}
// Cor do desenho num ponto, ou "" se for vazio.
EMSCRIPTEN_KEEPALIVE const char* ponte_pixel(int x, int y) {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  auto s = e ? e->sprite() : nullptr;
  if (!s || x < 0 || y < 0 || x >= s->width() || y >= s->height()) return da("");
  doc::ImageRef im(doc::Image::create(doc::IMAGE_RGB, 1, 1));
  doc::clear_image(im.get(), 0);
  render::Render().renderSprite(im.get(), s, e->frame(), gfx::Clip(0, 0, x, y, 1, 1));
  auto q = im->getPixel(0, 0);
  if (!doc::rgba_geta(q)) return da("");
  char b[12];
  snprintf(b, sizeof b, "#%02x%02x%02x", doc::rgba_getr(q), doc::rgba_getg(q), doc::rgba_getb(q));
  return da(b);
}
// fase: 0 mostra com estes valores, 1 confirma, 2 desiste
EMSCRIPTEN_KEEPALIVE void ponte_filtro(int fase, const char* nome, const char* valores, int onde) {
  std::string n = nome;
  auto v = numeros(valores);
  depois([=] {
    if (!pronto()) return;
    if (fase == 0) { filtroVolta(); if (v.size() >= 1) { auto p = v; if (p.size() < 8) p.resize(8); filtroAplica(n, p, onde); } }
    else if (fase == 2) filtroVolta();
    else if (filtroAntes && filtroDoc == docAt()) {
      auto sw = filtroAntes;
      sw->swap();                                          // volta ao que era antes de abrir a transação
      filtroAntes.reset();
      if (!sw->cels.empty()) muda("Filtro", [&](doc::Sprite*, Transaction& tr, DocumentApi&) { sw->swap(); tr.execute(new cmd::SwapSprite(sw)); return true; });
      update_screen_for_document(filtroDoc);
    }
  });
}
// Balde em tudo: troca a cor debaixo do dedo onde ela aparecer. onde: 0 camada, 1 camada em todos os quadros, 2 todas as camadas, 3 tudo.
EMSCRIPTEN_KEEPALIVE void ponte_baldet(int x, int y, const char* cor, int onde, int tol) {
  auto c = corDe(cor);
  depois([=] {
    auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
    auto s = e ? e->sprite() : nullptr;
    if (!s || !docAt()) return;
    doc::color_t de = 0;
    auto ve = [&](doc::Layer* l) {
      auto q = l && l->isImage() && !l->isGroup() && !l->isTilemap() && l->isVisible() && l->isEditable() ? l->cel(e->frame()) : nullptr;
      if (q && q->image() && q->bounds().contains(gfx::Point(x, y))) de = rgbaDe(s, q->image(), x - q->x(), y - q->y());
      return doc::rgba_geta(de) > 0;
    };
    if (onde < 2) ve(e->layer());
    else { auto v = s->folder()->getLayersList(); for (auto i = v.rbegin(); i != v.rend(); ++i) if (ve(*i)) break; }
    if (!doc::rgba_geta(de)) { EM_ASM({ if (Module.baldeVazio) Module.baldeVazio(); }); return; }
    filtroVolta();
    filtroAplica("troca", { doc::rgba_getr(de), doc::rgba_getg(de), doc::rgba_getb(de), c.getRed(), c.getGreen(), c.getBlue(), tol, 0 }, onde);
    if (!filtroAntes) return;
    auto sw = filtroAntes;
    sw->swap();
    filtroAntes.reset();
    if (!sw->cels.empty()) muda("Balde", [&](doc::Sprite*, Transaction& tr, DocumentApi&) { sw->swap(); tr.execute(new cmd::SwapSprite(sw)); return true; });
    update_screen_for_document(docAt());
  });
}
// Folha com todos os quadros (camada -1: o desenho inteiro) ou com os blocos do conjunto.
EMSCRIPTEN_KEEPALIVE void ponte_folha(const char* arq, int conjunto, int cols, int pedido) {
  std::string a = arq;
  depois([=] {
    int ok = 0;
    auto s = docAt() ? docAt()->sprite() : nullptr;
    if (s && cols > 0) {
      auto c = conjunto >= 0 ? s->extra()->set(conjunto) : nullptr;
      int n = c ? int(c->tiles.size()) : int(s->totalFrames()), w = c ? c->tw : s->width(), h = c ? c->th : s->height();
      int lin = (n + cols - 1) / cols;
      if (conjunto < 0 || c) {
        doc::ImageRef im(doc::Image::create(doc::IMAGE_RGB, w * cols, h * lin));
        doc::clear_image(im.get(), 0);
        for (int i = 0; i < n; ++i) {
          int x0 = i % cols * w, y0 = i / cols * h;
          doc::ImageRef q;
          if (!c) {
            q.reset(doc::Image::create(doc::IMAGE_RGB, w, h));
            doc::clear_image(q.get(), 0);
            render::Render r;
            r.renderSprite(q.get(), s, i);
          }
          for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) im->putPixel(x0 + x, y0 + y, c ? rgbaDe(s, c->tiles[i].get(), x, y) : q->getPixel(x, y));
        }
        ok = gravaImagem(a, im.get());
      }
    }
    EM_ASM({ Module.gravou($0, $1); }, pedido, ok);
  });
}
// Os mapas de blocos de cada camada: grade, posição e opacidade em cada quadro.
EMSCRIPTEN_KEEPALIVE const char* ponte_mapas() {
  auto d = docAt();
  std::string o = "[";
  if (d && d->sprite()) {
    auto s = d->sprite();
    for (auto l : s->folder()->getLayersList()) {
      if (!l->isTilemap()) continue;
      if (o.size() > 1) o += ',';
      o += "{\"n\":"; aspas(o, l->name());
      o += ",\"v\":" + std::to_string(int(l->isVisible())) + ",\"set\":" + std::to_string(l->tileset()) + ",\"o\":" + std::to_string(static_cast<doc::LayerImage*>(l)->opacity()) + ",\"q\":[";
      bool p = true;
      for (doc::frame_t f = 0; f < s->totalFrames(); ++f) {
        auto c = l->cel(f);
        auto g = c ? c->data()->grid() : nullptr;
        if (!g) continue;
        if (!p) o += ',';
        p = false;
        o += "{\"f\":" + std::to_string(f) + ",\"x\":" + std::to_string(g->pos.x) + ",\"y\":" + std::to_string(g->pos.y) + ",\"w\":" + std::to_string(g->w) + ",\"h\":" + std::to_string(g->h) + ",\"t\":[";
        for (size_t i = 0; i < g->t.size(); ++i) { if (i) o += ','; o += std::to_string(g->t[i]); }
        o += "]}";
      }
      o += "]}";
    }
  }
  return da(o + "]");
}
// Para achar defeito de tela: tamanhos, onde a janela está e a cor num ponto da imagem do motor.
EMSCRIPTEN_KEEPALIVE const char* ponte_diag(int x, int y) {
  auto m = ui::Manager::getDefault();
  auto d = m->getDisplay();
  auto s = d->getSurface();
  auto w = App::instance()->mainWindow();
  auto e = UIContext::instance()->activeEditor();
  auto c = s->getPixel(x, y);
  char b[400];
  auto cl = s->getClipBounds();
  snprintf(b, sizeof b, "tela %dx%d sup %dx%d ger %dx%d jan %d,%d %dx%d vis %d%d ed %d,%d %dx%d vis %d cor %d,%d,%d corte %d,%d %dx%d filhos %d", d->width(), d->height(), s->width(), s->height(), m->bounds().w, m->bounds().h,
    w->bounds().x, w->bounds().y, w->bounds().w, w->bounds().h, int(m->isVisible()), int(w->isVisible()), e ? e->bounds().x : 0, e ? e->bounds().y : 0, e ? e->bounds().w : 0, e ? e->bounds().h : 0, e ? int(e->isVisible()) : 0,
    gfx::getr(c), gfx::getg(c), gfx::getb(c), cl.x, cl.y, cl.w, cl.h, int(m->children().size()));
  return da(b);
}
}

// Grade do desenho aberto, e as preferências do motor que fazem sentido no celular.
static app::Color corDe(const std::string& c) {
  unsigned v = c.size() == 7 ? std::strtoul(c.c_str() + 1, nullptr, 16) : 0;
  return app::Color::fromRgb(v >> 16 & 255, v >> 8 & 255, v & 255);
}
static std::string corEm(const app::Color& c) { char b[8]; snprintf(b, sizeof b, "#%02x%02x%02x", c.getRed(), c.getGreen(), c.getBlue()); return b; }
extern "C" {
EMSCRIPTEN_KEEPALIVE const char* ponte_prefs() {
  if (!pronto()) return da("null");
  auto& g = Preferences::instance();
  auto& d = g.document(docAt());
  auto r = d.grid.bounds();
  std::string o = "{\"grade\":[" + std::to_string(r.x) + "," + std::to_string(r.y) + "," + std::to_string(r.w) + "," + std::to_string(r.h) + "]";
  auto n = [&](const char* k, int v) { o += std::string(",\"") + k + "\":" + std::to_string(v); };
  auto c = [&](const char* k, const app::Color& v) { o += std::string(",\"") + k + "\":\"" + corEm(v) + "\""; };
  n("imaDaGrade", d.grid.snap()); c("corGrade", d.grid.color()); n("forcaGrade", d.grid.opacity()); c("corPixel", d.pixelGrid.color()); n("forcaPixel", d.pixelGrid.opacity());
  n("fundo", int(d.bg.type())); n("fundoZoom", d.bg.zoom()); c("fundo1", d.bg.color1()); c("fundo2", d.bg.color2());
  n("autoGrade", d.grid.autoOpacity()); n("autoPixel", d.pixelGrid.autoOpacity());
  if (auto e = UIContext::instance()->activeEditor()) {            // para a foto da câmera ficar igual ao desenho parado
    auto v = ui::View::getView(e);
    auto q = v ? v->viewportBounds() : e->bounds();
    o += ",\"vista\":[" + std::to_string(q.x) + "," + std::to_string(q.y) + "," + std::to_string(q.w) + "," + std::to_string(q.h) + "]";
    n("sim", Preferences::instance().symmetryMode.enabled() ? int(d.symmetry.mode()) : 0); n("simX", d.symmetry.xAxis()); n("simY", d.symmetry.yAxis());
  }
  n("desfazMB", g.undo.sizeLimit()); n("desfazVai", g.undo.gotoModified()); n("desfazLivre", g.undo.allowNonlinearHistory());
  n("volta", g.general.rewindOnStop()); n("selOpaca", g.selection.autoOpaque()); n("selFica", g.selection.keepSelectionAfterClear()); n("pisca", g.experimental.flashLayer()); n("pincel", int(g.editor.brushPreview()));
  return da(o + "}");
}
EMSCRIPTEN_KEEPALIVE void ponte_pref(const char* qual, const char* valor) {
  std::string q = qual, t = valor;
  depois([q, t] {
    if (!pronto()) return;
    auto& g = Preferences::instance();
    int v = std::atoi(t.c_str());
    for (auto d : { &g.document(nullptr), docAt() ? &g.document(docAt()) : nullptr }) {       // vale para este desenho e para os próximos
      if (!d) continue;
      if (q == "grade") { auto b = numeros(t); if (b.size() == 4 && b[2] > 0 && b[3] > 0) d->grid.bounds(gfx::Rect(b[0], b[1], b[2], b[3])); }
      else if (q == "imaDaGrade") d->grid.snap(v != 0);
      else if (q == "corGrade") d->grid.color(corDe(t));
      else if (q == "forcaGrade") d->grid.opacity(v);
      else if (q == "corPixel") d->pixelGrid.color(corDe(t));
      else if (q == "forcaPixel") d->pixelGrid.opacity(v);
      else if (q == "fundo") d->bg.type(app::gen::BgType(v));
      else if (q == "fundoZoom") d->bg.zoom(v != 0);
      else if (q == "fundo1") d->bg.color1(corDe(t));
      else if (q == "fundo2") d->bg.color2(corDe(t));
    }
    if (q == "desfazMB") g.undo.sizeLimit(v);
    else if (q == "desfazVai") g.undo.gotoModified(v != 0);
    else if (q == "desfazLivre") g.undo.allowNonlinearHistory(v != 0);
    else if (q == "volta") g.general.rewindOnStop(v != 0);
    else if (q == "selOpaca") g.selection.autoOpaque(v != 0);
    else if (q == "selFica") g.selection.keepSelectionAfterClear(v != 0);
    else if (q == "pisca") g.experimental.flashLayer(v != 0);
    else if (q == "pincel") g.editor.brushPreview(app::gen::BrushPreview(v));
    g.save();
    if (docAt()) update_screen_for_document(docAt());
  });
}

// O que a ferramenta de agora tem além dos botões de baixo.
extern "C" {
EMSCRIPTEN_KEEPALIVE const char* ponte_ferr() {
  if (!pronto()) return da("null");
  auto t = App::instance()->activeTool();
  if (!t) return da("null");
  auto& g = Preferences::instance();
  auto& p = g.tool(t);
  auto i = t->getInk(0);
  auto f = t->getPointShape(0);
  std::string o = "{\"x\":0";
  auto n = [&](const char* k, int v) { o += std::string(",\"") + k + "\":" + std::to_string(v); };
  if ((i->isPaint() || i->isEffect()) && !f->isFloodFill() && p.brush.size() > 1 && int(p.brush.type()) > 0) n("angulo", p.brush.angle());
  if (f->isSpray()) { n("sprayL", p.spray.width()); n("sprayV", p.spray.speed()); }
  if (f->isFloodFill()) { n("baldeG", int(p.floodfill.stopAtGrid())); n("baldeR", int(p.floodfill.referTo())); }
  if (i->isSelection()) { n("selM", int(g.selection.mode())); n("selO", g.selection.opaque()); n("selR", int(g.selection.rotationAlgorithm())); n("selP", g.selection.pivotVisibility()); }
  if (i->isEyedropper()) { n("gotaC", int(g.eyedropper.channel())); n("gotaA", int(g.eyedropper.sample())); }
  if (App::instance()->contextBar()->activeBrush() && App::instance()->contextBar()->activeBrush()->type() == doc::kImageBrushType && i->isPaint()) n("padrao", int(g.brush.pattern()));
  if (i->isCelMovement()) n("moveA", g.editor.autoSelectLayer());
  if (i->isPaint() && p.ink() == app::tools::InkType::SHADING) {
    o += ",\"tons\":[";
    bool v = false;
    for (auto& c : App::instance()->contextBar()->shadeColors()) { if (v) o += ','; v = true; o += std::to_string(c.getIndex()); }
    o += "]";
  }
  return da(o + "}");
}
EMSCRIPTEN_KEEPALIVE void ponte_ferr_poe(const char* qual, const char* valor) {
  std::string q = qual, tx = valor;
  depois([q, tx] {
    auto t = pronto() ? App::instance()->activeTool() : nullptr;
    if (!t) return;
    auto& g = Preferences::instance();
    auto& p = g.tool(t);
    int v = std::atoi(tx.c_str());
#define POE(op) op(static_cast<std::decay_t<decltype(op())>>(v))
    if (q == "angulo") p.brush.angle(v);
    else if (q == "sprayL") p.spray.width(std::max(1, v));
    else if (q == "sprayV") p.spray.speed(std::max(1, v));
    else if (q == "baldeG") POE(p.floodfill.stopAtGrid);
    else if (q == "baldeR") POE(p.floodfill.referTo);
    else if (q == "selM") POE(g.selection.mode);
    else if (q == "selO") g.selection.opaque(v != 0);
    else if (q == "selR") POE(g.selection.rotationAlgorithm);
    else if (q == "selP") g.selection.pivotVisibility(v != 0);
    else if (q == "gotaC") POE(g.eyedropper.channel);
    else if (q == "gotaA") POE(g.eyedropper.sample);
    else if (q == "padrao") POE(g.brush.pattern);
    else if (q == "moveA") g.editor.autoSelectLayer(v != 0);
    else if (q == "tons") { app::Shade s; for (int k : numeros(tx)) s.push_back(app::Color::fromIndex(k)); App::instance()->contextBar()->setShadeColors(s); }
#undef POE
    if (q != "tons") App::instance()->contextBar()->updateForActiveTool();
  });
}
}

// ---------- alpha 44: trama, empurrar pixels, Scale2x, movimento, cores e pincéis ----------
EMSCRIPTEN_KEEPALIVE void ponte_trama(int n) { depois([n] { app::tools::dither_level = n; }); }
EMSCRIPTEN_KEEPALIVE void ponte_trama2(int n) { depois([n] { app::tools::dither_two = n != 0; }); }
EMSCRIPTEN_KEEPALIVE int ponte_trama_at() { return app::tools::dither_level; }
}
static struct { doc::ImageRef im; gfx::Rect r; std::vector<float> u, v; doc::CelData* d = nullptr; } EMP;
static bool empAbre() {
  auto e = UIContext::instance()->activeEditor();
  auto d = docAt();
  if (!e || !d || !d->sprite() || !e->layer() || !e->layer()->isImage() || e->layer()->isGroup() || e->layer()->isTilemap()) return false;
  auto s = d->sprite();
  auto c = e->layer()->cel(e->frame());
  if (!c || !c->image()) return false;
  auto sw = std::make_shared<SpriteSwap>();
  sw->sprite = s->id();
  sw->keep(c->data());
  EMP.r = c->bounds().createUnion(s->bounds());
  auto o = c->image();
  EMP.im.reset(doc::Image::create(o->pixelFormat(), EMP.r.w, EMP.r.h));
  EMP.im->setMaskColor(o->maskColor());
  doc::clear_image(EMP.im.get(), o->pixelFormat() == doc::IMAGE_INDEXED ? o->maskColor() : 0);
  doc::copy_image(EMP.im.get(), o, c->x() - EMP.r.x, c->y() - EMP.r.y);
  EMP.u.assign(size_t(EMP.r.w) * EMP.r.h, 0.f);
  EMP.v = EMP.u;
  EMP.d = c->data();
  c->data()->setImage(doc::ImageRef(doc::Image::createCopy(EMP.im.get())));
  c->data()->setPosition(EMP.r.origin());
  filtroAntes = sw;
  filtroDoc = d;
  return true;
}
extern "C" {
// modo: 0 empurra, 1 incha, 2 encolhe, 3 gira, 4 volta ao que era. As medidas vêm em centésimos de pixel.
EMSCRIPTEN_KEEPALIVE void ponte_empurra(int modo, int x100, int y100, int dx100, int dy100, int raio, int forca) {
  depois([=] {
    if (!pronto()) return;
    if (!filtroAntes || filtroDoc != docAt()) { filtroVolta(); if (!empAbre()) return; }
    auto d = docAt();
    auto mask = d->isMaskVisible() ? d->mask() : nullptr;
    int W = EMP.r.w, H = EMP.r.h;
    float cx = x100 / 100.f - EMP.r.x, cy = y100 / 100.f - EMP.r.y, R = std::max(1, raio), F = forca / 100.f, dx = dx100 / 100.f, dy = dy100 / 100.f;
    int x0 = std::max(0, int(cx - R)), x1 = std::min(W - 1, int(cx + R) + 1), y0 = std::max(0, int(cy - R)), y1 = std::min(H - 1, int(cy + R) + 1);
    if (x0 > x1 || y0 > y1) return;
    auto u0 = EMP.u, v0 = EMP.v;
    auto im = EMP.d->image();
    auto le = [&](const std::vector<float>& f, float x, float y) {          // entre vizinhos
      x = std::max(0.f, std::min(W - 1.f, x)); y = std::max(0.f, std::min(H - 1.f, y));
      int a = int(x), b = int(y), a1 = std::min(W - 1, a + 1), b1 = std::min(H - 1, b + 1);
      float p = x - a, q = y - b;
      return (f[b * W + a] * (1 - p) + f[b * W + a1] * p) * (1 - q) + (f[b1 * W + a] * (1 - p) + f[b1 * W + a1] * p) * q;
    };
    for (int y = y0; y <= y1; ++y)
      for (int x = x0; x <= x1; ++x) {
        float px = x + .5f - cx, py = y + .5f - cy, k = (px * px + py * py) / (R * R);
        if (k >= 1 || (mask && !mask->containsPoint(x + EMP.r.x, y + EMP.r.y))) continue;
        float w = (1 - k) * (1 - k) * F, sx = 0, sy = 0;
        size_t i = size_t(y) * W + x;
        if (modo == 0) { sx = dx * w; sy = dy * w; }
        else if (modo == 1) { sx = px * w * .12f; sy = py * w * .12f; }
        else if (modo == 2) { sx = -px * w * .14f; sy = -py * w * .14f; }
        else if (modo == 3) { float a = w * .12f; sx = px - (px * std::cos(a) + py * std::sin(a)); sy = py - (-px * std::sin(a) + py * std::cos(a)); }
        else { EMP.u[i] = u0[i] * (1 - w * .3f); EMP.v[i] = v0[i] * (1 - w * .3f); }
        if (modo != 4) { EMP.u[i] = sx + le(u0, x - sx, y - sy); EMP.v[i] = sy + le(v0, x - sx, y - sy); }
        int a = int(std::floor(x + .5f - EMP.u[i])), b = int(std::floor(y + .5f - EMP.v[i]));
        im->putPixel(x, y, a < 0 || b < 0 || a >= W || b >= H ? (im->pixelFormat() == doc::IMAGE_INDEXED ? im->maskColor() : 0) : EMP.im->getPixel(a, b));
      }
    update_screen_for_document(d);
  });
}
}
static doc::ImageRef epx2(const doc::Image* a) {
  int W = a->width(), H = a->height();
  doc::ImageRef r(doc::Image::create(a->pixelFormat(), W * 2, H * 2));
  r->setMaskColor(a->maskColor());
  auto g = [&](int x, int y) { return a->getPixel(grampoA(x, W), grampoA(y, H)); };
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    auto P = g(x, y), A = g(x, y - 1), B = g(x + 1, y), C = g(x - 1, y), D = g(x, y + 1);
    r->putPixel(x * 2, y * 2, C == A && C != D && A != B ? A : P);
    r->putPixel(x * 2 + 1, y * 2, A == B && A != C && B != D ? B : P);
    r->putPixel(x * 2, y * 2 + 1, D == C && D != B && C != A ? C : P);
    r->putPixel(x * 2 + 1, y * 2 + 1, B == D && B != A && D != C ? D : P);
  }
  return r;
}
static doc::ImageRef epx3(const doc::Image* a) {
  int W = a->width(), H = a->height();
  doc::ImageRef r(doc::Image::create(a->pixelFormat(), W * 3, H * 3));
  r->setMaskColor(a->maskColor());
  auto g = [&](int x, int y) { return a->getPixel(grampoA(x, W), grampoA(y, H)); };
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    auto A = g(x - 1, y - 1), B = g(x, y - 1), C = g(x + 1, y - 1), D = g(x - 1, y), E = g(x, y), F = g(x + 1, y), G = g(x - 1, y + 1), K = g(x, y + 1), I = g(x + 1, y + 1);
    doc::color_t o[9] = { E, E, E, E, E, E, E, E, E };
    if (B != K && D != F) {
      o[0] = D == B ? D : E; o[1] = (D == B && E != C) || (B == F && E != A) ? B : E; o[2] = B == F ? F : E;
      o[3] = (D == B && E != G) || (D == K && E != A) ? D : E; o[5] = (B == F && E != I) || (K == F && E != C) ? F : E;
      o[6] = D == K ? D : E; o[7] = (D == K && E != I) || (K == F && E != G) ? K : E; o[8] = K == F ? F : E;
    }
    for (int i = 0; i < 9; ++i) r->putPixel(x * 3 + i % 3, y * 3 + i / 3, o[i]);
  }
  return r;
}
// Movimento pronto: 0 onda de lado, 1 onda em pé, 2 balanço, 3 flutuar, 4 deslizar de lado, 5 deslizar em pé
static doc::ImageRef mexe(const doc::Image* a, gfx::Point& pos, const gfx::Rect& s, int tipo, double amp, double comp, int i, int n) {
  const double pi2 = 6.283185307179586, f = double(i) / n;
  int m = tipo < 4 ? int(std::ceil(std::abs(amp))) : 0;
  gfx::Rect c(pos.x, pos.y, a->width(), a->height()), r = tipo < 4 ? gfx::Rect(c.x - m, c.y - m, c.w + 2 * m, c.h + 2 * m) : s;
  doc::color_t z = a->pixelFormat() == doc::IMAGE_INDEXED ? a->maskColor() : 0;
  doc::ImageRef o(doc::Image::create(a->pixelFormat(), r.w, r.h));
  o->setMaskColor(a->maskColor());
  auto roda = [](int v, int t) { v %= t; return v < 0 ? v + t : v; };
  for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
    int X = x + r.x, Y = y + r.y;
    if (tipo == 0) X -= int(std::lround(amp * std::sin(pi2 * ((Y - c.y) / comp - f))));
    else if (tipo == 1) Y -= int(std::lround(amp * std::sin(pi2 * ((X - c.x) / comp - f))));
    else if (tipo == 2) X -= int(std::lround(amp * std::sin(pi2 * f) * (c.y + c.h - 1 - Y) / std::max(1, c.h - 1)));
    else if (tipo == 3) Y -= int(std::lround(amp * std::sin(pi2 * f)));
    else if (tipo == 4) X = s.x + roda(X - s.x - int(std::lround(s.w * amp * f)), s.w);
    else Y = s.y + roda(Y - s.y - int(std::lround(s.h * amp * f)), s.h);
    o->putPixel(x, y, c.contains(gfx::Point(X, Y)) ? a->getPixel(X - c.x, Y - c.y) : z);
  }
  pos = r.origin();
  return o;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE uint8_t* ponte_mexe(int tipo, int amp10, int comp, int i, int n) {
  static std::vector<uint8_t> px;
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  auto s = e ? e->sprite() : nullptr;
  auto c = s && e->layer() && e->layer()->isImage() ? e->layer()->cel(e->frame()) : nullptr;
  if (!c || !c->image()) return nullptr;
  auto pos = c->position();
  auto im = mexe(c->image(), pos, s->bounds(), tipo, amp10 / 10., std::max(1, comp), i, std::max(1, n));
  px.assign(size_t(s->width()) * s->height() * 4, 0);
  for (int y = 0; y < s->height(); ++y) for (int x = 0; x < s->width(); ++x) {
    int u = x - pos.x, v = y - pos.y;
    if (u < 0 || v < 0 || u >= im->width() || v >= im->height()) continue;
    auto q = rgbaDe(s, im.get(), u, v);
    size_t k = (size_t(y) * s->width() + x) * 4;
    px[k] = doc::rgba_getr(q); px[k + 1] = doc::rgba_getg(q); px[k + 2] = doc::rgba_getb(q); px[k + 3] = doc::rgba_geta(q);
  }
  return px.data();
}
// Cores diferentes no desenho todo e quantos pixels cada uma tem: "rrggbb:n,..."
EMSCRIPTEN_KEEPALIVE const char* ponte_cores() {
  auto d = docAt();
  if (!d || !d->sprite()) return da("");
  auto s = d->sprite();
  std::map<unsigned, int> m;
  for (auto c : s->uniqueCels()) {
    if (!c->image() || c->layer()->isReference()) continue;
    auto im = c->image();
    for (int y = 0; y < im->height(); ++y) for (int x = 0; x < im->width(); ++x) {
      auto q = rgbaDe(s, im, x, y);
      if (doc::rgba_geta(q)) { if (m.size() < 4096 || m.count(q & 0xffffff)) ++m[q & 0xffffff]; }
    }
  }
  std::vector<std::pair<int, unsigned>> v;
  for (auto& x : m) v.push_back({ -x.second, x.first });
  std::sort(v.begin(), v.end());
  std::string o;
  char b[32];
  for (auto& x : v) { snprintf(b, sizeof b, "%s%02x%02x%02x:%d", o.empty() ? "" : ",", x.second & 255, x.second >> 8 & 255, x.second >> 16 & 255, -x.first); o += b; }
  return da(o);
}
// op: epx (a = 2, 3 ou 4), mexe ("tipo,amp10,comp,n"), paleta (a = 1 junta à de agora)
EMSCRIPTEN_KEEPALIVE void ponte_mesa(const char* op, int a, const char* txt) {
  std::string q = op, t = txt ? txt : "";
  depois([=] {
    auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
    if (!e || !docAt() || !docAt()->sprite()) return;
    if (e->isPlaying()) e->stop();
    if (q == "epx") muda("Scale2x", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
      std::vector<std::shared_ptr<doc::Cel>> cs;
      for (auto c : s->uniqueCels()) cs.push_back(c);
      for (auto c : cs) if (c->layer() && c->layer()->isTilemap()) return false;
      for (auto c : cs) {
        api.setCelPosition(s, c, c->x() * a, c->y() * a);
        if (!c->image()) continue;
        auto n = a == 3 ? epx3(c->image()) : epx2(c->image());
        if (a == 4) n = epx2(n.get());
        api.replaceImage(s, c->imageRef(), n);
      }
      docAt()->setMaskVisible(false);
      api.setSpriteSize(s, s->width() * a, s->height() * a);
      return true;
    });
    else if (q == "mexe") muda("Movimento", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
      auto v = numeros(t);
      auto l = dynamic_cast<doc::LayerImage*>(e->layer());
      if (v.size() != 4 || !l || l->isBackground() || l->isGroup() || l->isTilemap() || !l->isEditable()) return false;
      int f0 = e->frame(), n = std::max(2, std::min(120, v[3]));
      auto c = l->cel(f0);
      if (!c || !c->image()) return false;
      doc::ImageRef src(doc::Image::createCopy(c->image()));
      auto p0 = c->position();
      int op_ = c->opacity();
      while (s->totalFrames() < f0 + n) api.addFrame(s, s->totalFrames());
      for (int i = 0; i < n; ++i) {
        auto p = p0;
        auto im = mexe(src.get(), p, s->bounds(), v[0], v[1] / 10., std::max(1, v[2]), i, n);
        if (l->cel(f0 + i)) api.clearCel(l, f0 + i);
        auto novo = std::make_shared<doc::Cel>(doc::frame_t(f0 + i), im);
        novo->setPosition(p);
        novo->setOpacity(op_);
        api.addCel(l, novo);
      }
      return true;
    });
    else if (q == "assa") muda("Juntar recorte", [&](doc::Sprite* s, Transaction& tr, DocumentApi&) {   // corta de vez antes de juntar
      auto l = e->layer();
      auto o = ordemDe(s);
      int i = 0, n = int(o.size());
      while (i < n && o[i].first != l) ++i;
      if (i >= n || !l->isClipped() || !l->isEditable()) return false;
      int b = i - 1;
      while (b >= 0 && o[b].second == o[i].second && o[b].first->isClipped() && !o[b].first->isGroup()) --b;
      auto sw = std::make_shared<SpriteSwap>();
      sw->sprite = s->id();
      if (b >= 0 && o[b].second == o[i].second && !o[b].first->isGroup()) for (doc::frame_t f = 0; f < s->totalFrames(); ++f) {
        auto c = l->cel(f), k = o[b].first->cel(f);
        if (!c || !c->image()) continue;
        doc::ImageRef im(doc::Image::createCopy(c->image()));
        for (int y = 0; y < im->height(); ++y) for (int x = 0; x < im->width(); ++x) {
          int u = c->x() + x - (k ? k->x() : 0), v = c->y() + y - (k ? k->y() : 0);
          int a = k && k->image() && u >= 0 && v >= 0 && u < k->image()->width() && v < k->image()->height() ? doc::rgba_geta(rgbaDe(s, k->image(), u, v)) : 0;
          if (o[b].first->isBackground()) a = 255;
          auto p = im->getPixel(x, y);
          if (!a) im->putPixel(x, y, im->pixelFormat() == doc::IMAGE_INDEXED ? im->maskColor() : 0);
          else if (a < 255 && im->pixelFormat() == doc::IMAGE_RGB) im->putPixel(x, y, doc::rgba(doc::rgba_getr(p), doc::rgba_getg(p), doc::rgba_getb(p), doc::rgba_geta(p) * a / 255));
        }
        sw->keep(c->data());
        c->data()->setImage(im);
      }
      sw->keepLayers(s);
      l->setFlags(doc::LayerFlags(int(l->flags()) & ~int(doc::LayerFlags::Clip)));
      tr.execute(new cmd::SwapSprite(sw));
      return true;
    });
    else if (q == "paleta") muda("Paleta", [&](doc::Sprite* s, Transaction& tr, DocumentApi& api) {
      auto pp = doc::Palette::create(a ? s->palette(e->frame())->size() : 0);
      auto& p = *pp;
      p.setFrame(e->frame());
      if (a) s->palette(e->frame())->copyColorsTo(p);
      std::vector<doc::color_t> v;
      for (auto& x : corta(t, ',')) if (x.size() == 7) { auto c = corDe(x); v.push_back(doc::rgba(c.getRed(), c.getGreen(), c.getBlue(), 255)); }
      int n = p.size();
      p.resize(std::min(256, n + int(v.size())));
      for (size_t i = 0; i < v.size() && n + int(i) < p.size(); ++i) p.setEntry(n + i, v[i]);
      if (p.size() < 1) return false;
      api.setPalette(s, e->frame(), &p);
      return true;
    });
    if (docAt()) { set_current_palette(docAt()->sprite()->palette(e->frame()), true); update_screen_for_document(docAt()); }
  });
}
EMSCRIPTEN_KEEPALIVE const char* ponte_pinceis() {
  std::string o = "[";
  if (pronto()) {
    int i = 0;
    for (auto& b : App::instance()->brushes().getBrushSlots()) {
      ++i;
      if (b.isEmpty() || !b.brush()) continue;
      auto r = b.brush();
      auto im = r->image();
      if (!im) continue;
      if (o.size() > 1) o += ',';
      int w = std::min(im->width(), 48), h = std::min(im->height(), 48);
      o += "{\"s\":" + std::to_string(i) + ",\"t\":" + std::to_string(int(r->type())) + ",\"w\":" + std::to_string(im->width()) + ",\"h\":" + std::to_string(im->height()) + ",\"p\":\"";
      static const char* X = "0123456789abcdef";
      for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        auto q = im->getPixel(x, y);
        doc::color_t c = im->pixelFormat() == doc::IMAGE_RGB ? q : im->pixelFormat() == doc::IMAGE_GRAYSCALE ? doc::rgba(doc::graya_getv(q), doc::graya_getv(q), doc::graya_getv(q), doc::graya_geta(q)) : im->pixelFormat() == doc::IMAGE_INDEXED ? (q == im->maskColor() || !docAt() ? 0 : docAt()->sprite()->palette(0)->getEntry(q)) : (q ? doc::rgba(255, 255, 255, 255) : 0);
        for (int k = 0; k < 4; ++k) { int v = c >> (k * 8) & 255; o += X[v >> 4]; o += X[v & 15]; }
      }
      o += "\"}";
    }
  }
  return da(o + "]");
}
// op 0 usa, 1 apaga, 2 guarda o pincel de agora
EMSCRIPTEN_KEEPALIVE void ponte_pincel(int op, int slot) {
  depois([=] {
    if (!pronto()) return;
    auto& b = App::instance()->brushes();
    auto cb = App::instance()->contextBar();
    if (op == 0 && b.hasBrushSlot(slot)) {
      if (App::instance()->activeTool()->getInk(0)->isSelection()) App::instance()->activeToolManager()->setSelectedTool(App::instance()->toolBox()->getToolById(app::tools::WellKnownTools::Pencil));
      cb->setActiveBrushBySlot(slot);
    }
    else if (op == 1) b.removeBrushSlot(slot);
    else if (op == 2) {
      auto r = cb->activeBrush();
      if (r) b.addBrushSlot(BrushSlot(BrushSlot::Flags(int(BrushSlot::Flags::BrushType) | int(BrushSlot::Flags::BrushSize) | int(BrushSlot::Flags::BrushAngle)), doc::BrushRef(new doc::Brush(*r))));
    }
  });
}

// ---------- alpha 45: cores em arquivos fechados e o quadro que está tocando ----------
}
static bool trocaDoc(app::Document* d, unsigned de, unsigned para, int tol, int& n) {
  auto s = d->sprite();
  bool pal = false;
  auto bate = [&](doc::color_t q) {
    return std::max({ std::abs(int(doc::rgba_getr(q)) - int(de >> 16 & 255)), std::abs(int(doc::rgba_getg(q)) - int(de >> 8 & 255)), std::abs(int(doc::rgba_getb(q)) - int(de & 255)) }) <= tol;
  };
  auto nova = [&](doc::color_t q) { return doc::rgba(para >> 16 & 255, para >> 8 & 255, para & 255, doc::rgba_geta(q)); };
  std::set<int> sai;
  for (auto& p : s->getPalettes()) for (int i = 0; i < p->size(); ++i) {
    auto q = p->getEntry(i);
    if (doc::rgba_geta(q) && bate(q)) { sai.insert(i); p->setEntry(i, nova(q)); pal = true; }
  }
  auto muda1 = [&](doc::Image* im, bool fundo) {
    for (int y = 0; y < im->height(); ++y) for (int x = 0; x < im->width(); ++x) {
      auto q = im->getPixel(x, y);
      if (im->pixelFormat() == doc::IMAGE_RGB) { if (doc::rgba_geta(q) && bate(q)) { im->putPixel(x, y, nova(q)); ++n; } }
      else if (im->pixelFormat() == doc::IMAGE_INDEXED && sai.count(int(q)) && (fundo || q != im->maskColor())) ++n;
    }
  };
  for (auto c : s->uniqueCels()) if (c->image() && !c->layer()->isReference()) muda1(c->image(), c->layer()->isBackground());
  if (s->extra()) for (int i = 0; ; ++i) { auto t = s->extra()->set(i); if (!t) break; for (auto& b : t->tiles) if (b) muda1(b.get(), false); }
  return pal || n > 0;
}
extern "C" {
// Cores de um arquivo, sem abrir na tela: "rrggbb:n,...", ou "" se não deu para ler.
EMSCRIPTEN_KEEPALIVE const char* ponte_arq_cores(const char* arq) {
  try {
    std::unique_ptr<app::Document> d(app::load_document(nullptr, arq));
    if (!d || !d->sprite()) return da("");
    auto s = d->sprite();
    std::map<unsigned, int> m;
    for (auto c : s->uniqueCels()) {
      auto im = c->image();
      if (!im || c->layer()->isReference()) continue;
      for (int y = 0; y < im->height(); ++y) for (int x = 0; x < im->width(); ++x) {
        auto q = rgbaDe(s, im, x, y);
        if (doc::rgba_geta(q) && (m.size() < 1024 || m.count(q & 0xffffff))) ++m[q & 0xffffff];
      }
    }
    std::string o;
    char b[32];
    for (auto& x : m) { snprintf(b, sizeof b, "%s%02x%02x%02x:%d", o.empty() ? "" : ",", x.first & 255, x.first >> 8 & 255, x.first >> 16 & 255, x.second); o += b; }
    return da(o.empty() ? "vazio" : o);
  } catch (...) { return da(""); }
}
// Troca uma cor em um arquivo e grava em outro caminho. Devolve quantos pixels, ou -1 se algo falhou.
EMSCRIPTEN_KEEPALIVE int ponte_arq_troca(const char* arq, const char* sai, const char* de, const char* para, int tol) {
  try {
    std::unique_ptr<app::Document> d(app::load_document(nullptr, arq));
    if (!d || !d->sprite()) return -1;
    int n = 0;
    if (!trocaDoc(d.get(), std::strtoul(de + 1, nullptr, 16), std::strtoul(para + 1, nullptr, 16), tol, n) || !n) return 0;
    std::unique_ptr<FileOp> f(FileOp::createSaveDocumentOperation(UIContext::instance(), d.get(), sai, ""));
    if (!f) return -1;
    f->operate(); f->done();
    return f->hasError() ? -1 : n;
  } catch (...) { return -1; }
}
// Quadro de agora, e +65536 quando a animação está tocando.
EMSCRIPTEN_KEEPALIVE int ponte_toca() {
  auto e = pronto() ? UIContext::instance()->activeEditor() : nullptr;
  return e && e->sprite() ? int(e->frame()) + (e->isPlaying() ? 65536 : 0) : -1;
}
}
