// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// LibreSprite | Copyright (C) 2026 KrathK9722 (Korite)
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/tiles.h"

#include "app/document.h"
#include "doc/cel.h"
#include "doc/document_event.h"
#include "doc/image.h"
#include "doc/layer.h"
#include "doc/primitives.h"
#include "doc/sprite.h"
#include "render/quantization.h"

#include <emscripten/emscripten.h>

#include <algorithm>
#include <map>
#include <set>
#include <unordered_map>

namespace app {

using namespace doc;

TileMode tile_mode = TileMode::Auto;
bool (*layer_hook)(const char* action, int a, int b) = nullptr;

bool shell_window(const char* name, int id)
{
  return EM_ASM_INT({ return Module.pedeJanela ? Module.pedeJanela(UTF8ToString($0), $1): 0; }, name, id) != 0;
}

namespace {

typedef std::vector<color_t> Px;

inline color_t norm(color_t c, PixelFormat f)
{
  if (f == IMAGE_RGB) return rgba_geta(c) ? c: 0;
  if (f == IMAGE_GRAYSCALE) return graya_geta(c) ? c: 0;
  return c;
}

int mod(int a, int b) { a %= b; return a < 0 ? a+b: a; }
int divf(int a, int b) { return (a - mod(a, b)) / b; }

Px pixels(const Image* im, int x0, int y0, int w, int h, color_t empty)
{
  Px p(size_t(w)*h, empty);
  PixelFormat f = im->pixelFormat();
  for (int y=std::max(0, -y0); y<h && y0+y<im->height(); ++y)
    for (int x=std::max(0, -x0); x<w && x0+x<im->width(); ++x)
      p[size_t(y)*w+x] = norm(im->getPixel(x0+x, y0+y), f);
  return p;
}

ImageRef image_of(const Px& p, int w, int h, PixelFormat f, color_t mask)
{
  ImageRef im(Image::create(f, w, h));
  im->setMaskColor(mask);
  for (int y=0; y<h; ++y)
    for (int x=0; x<w; ++x)
      im->putPixel(x, y, p[size_t(y)*w+x]);
  return im;
}

// Pixels of the tile as they are seen with the given flips
Px flipped(const Px& p, int w, int h, uint32_t fl)
{
  if (w != h) fl &= ~kTileFlipD;
  if (!(fl & ~kTileId)) return p;
  Px r(p.size());
  for (int y=0; y<h; ++y)
    for (int x=0; x<w; ++x) {
      int u = (fl & kTileFlipX ? w-1-x: x), v = (fl & kTileFlipY ? h-1-y: y);
      if (fl & kTileFlipD) std::swap(u, v);
      r[size_t(y)*w+x] = p[size_t(v)*w+u];
    }
  return r;
}

// The contrary: pixels of the tile, given how they are seen
Px unflipped(const Px& p, int w, int h, uint32_t fl)
{
  if (w != h) fl &= ~kTileFlipD;
  if (!(fl & ~kTileId)) return p;
  Px r(p.size());
  for (int y=0; y<h; ++y)
    for (int x=0; x<w; ++x) {
      int u = (fl & kTileFlipX ? w-1-x: x), v = (fl & kTileFlipY ? h-1-y: y);
      if (fl & kTileFlipD) std::swap(u, v);
      r[size_t(v)*w+u] = p[size_t(y)*w+x];
    }
  return r;
}

size_t hash_of(const Px& p)
{
  uint64_t h = 1469598103934665603ull;
  for (color_t c : p) { h ^= c; h *= 1099511628211ull; }
  return size_t(h ^ (h >> 32));
}

struct Work {                   // one tileset being updated
  std::shared_ptr<Tileset> set;
  bool changed = false;
  std::vector<Px> px;
  std::unordered_multimap<size_t, int> byHash;
  std::vector<int> uses;
  std::set<int> updated;        // tiles whose pixels changed

  void load(PixelFormat f, color_t mask) {
    px.clear();
    byHash.clear();
    for (size_t i=0; i<set->tiles.size(); ++i) {
      px.push_back(pixels(set->tiles[i].get(), 0, 0, set->tw, set->th, f == IMAGE_INDEXED ? mask: 0));
      if (i) byHash.emplace(hash_of(px.back()), int(i));
    }
    uses.assign(px.size(), 0);
  }
  void put(int i, const Px& p, PixelFormat f, color_t mask) {
    changed = true;
    if (i == int(px.size())) {
      px.push_back(p);
      uses.push_back(0);
      set->tiles.push_back(image_of(p, set->tw, set->th, f, mask));
    }
    else {
      auto r = byHash.equal_range(hash_of(px[i]));
      for (auto it=r.first; it!=r.second; ++it)
        if (it->second == i) { byHash.erase(it); break; }
      px[i] = p;
      set->tiles[i] = image_of(p, set->tw, set->th, f, mask);
      updated.insert(i);
    }
    byHash.emplace(hash_of(p), i);
  }
  uint32_t find(const Px& p) {
    std::vector<uint32_t> flips(1, 0);
    uint32_t a[3] = { set->flags & 8 ? kTileFlipX: 0, set->flags & 16 ? kTileFlipY: 0,
                      (set->flags & 32) && set->tw == set->th ? kTileFlipD: 0 };
    for (uint32_t f : a)
      if (f)
        for (size_t n=flips.size(), k=0; k<n; ++k) flips.push_back(flips[k] | f);
    for (uint32_t f : flips) {
      Px q = unflipped(p, set->tw, set->th, f);
      auto r = byHash.equal_range(hash_of(q));
      int best = 0;
      for (auto it=r.first; it!=r.second; ++it)
        if (px[it->second] == q && (!best || it->second < best)) best = it->second;
      if (best) return uint32_t(best) | f;
    }
    return 0;
  }
};

struct Item {
  CelData* data;
  int setId;
  Layer* layer;
  bool dirty = false;           // the pixels changed
  std::shared_ptr<TileGrid> grid;
  struct Cell { int i; uint32_t old; Px px; };
  std::vector<Cell> cells;      // cells with other pixels
};

} // anonymous namespace

ImageRef empty_tile(const Tileset& set, PixelFormat format, color_t mask)
{
  ImageRef im(Image::create(format, set.tw, set.th));
  im->setMaskColor(mask);
  clear_image(im.get(), format == IMAGE_INDEXED ? mask: 0);
  return im;
}

ImageRef render_tile_grid(const TileGrid& g, const Tileset& set, PixelFormat format, color_t mask)
{
  ImageRef im(Image::create(format, g.w*set.tw, g.h*set.th));
  im->setMaskColor(mask);
  clear_image(im.get(), format == IMAGE_INDEXED ? mask: 0);
  std::map<uint32_t, Px> seen;
  for (int j=0; j<g.h; ++j)
    for (int i=0; i<g.w; ++i) {
      uint32_t t = g.at(i, j);
      if (!(t & kTileId) || (t & kTileId) >= set.tiles.size()) continue;
      auto it = seen.find(t);
      if (it == seen.end())
        it = seen.emplace(t, flipped(pixels(set.tiles[t & kTileId].get(), 0, 0, set.tw, set.th, 0), set.tw, set.th, t)).first;
      const Px& p = it->second;
      for (int y=0; y<set.th; ++y)
        for (int x=0; x<set.tw; ++x)
          im->putPixel(i*set.tw+x, j*set.th+y, p[size_t(y)*set.tw+x]);
    }
  return im;
}

//////////////////////////////////////////////////////////////////////
// SpriteSwap

void SpriteSwap::keep(CelData* d)
{
  for (const auto& c : cels) if (c.id == d->id()) return;
  cels.push_back(Data { d->id(), d->imageRef(), d->position(), d->grid(), d->zIndex(), d->opacity() });
}

void SpriteSwap::keepLayers(Sprite* s)
{
  sprite = s->id();
  layers.clear();
  for (Layer* l : s->folder()->getLayersList())
    layers.push_back(Lay { l->id(), int(l->kind()), l->rawLevel(), l->tileset(), int(l->flags()) });
}

void SpriteSwap::swap()
{
  for (auto& c : cels) {
    CelData* d = get<CelData>(c.id);
    if (!d) continue;
    Data now { c.id, d->imageRef(), d->position(), d->grid(), d->zIndex(), d->opacity() };
    d->setImage(c.image);
    d->setPosition(c.pos);
    d->setGrid(c.grid);
    d->setZIndex(c.z);
    d->setOpacity(c.opacity);
    d->incrementVersion();
    c = now;
  }
  Sprite* s = get<Sprite>(sprite);
  if (s && extra) {
    SpriteExtraRef now = s->extra();
    s->setExtra(extra);
    extra = now;
  }
  if (s && !layers.empty()) {
    SpriteSwap now;
    now.keepLayers(s);
    Layer* after = nullptr;
    for (const auto& c : layers) {
      Layer* l = get<Layer>(c.id);
      if (!l || l->parent() != s->folder()) continue;
      s->folder()->stackLayer(l, after);
      after = l;
      l->setKind(LayerKind(c.kind));
      l->setLevel(c.level);
      l->setTileset(c.tileset);
      l->setFlags(LayerFlags(c.flags));
    }
    s->folder()->incrementVersion();
    layers = now.layers;
  }
}

size_t SpriteSwap::memSize() const
{
  size_t n = sizeof(*this);
  for (const auto& c : cels) {
    if (c.image) n += c.image->getMemSize();
    if (c.grid) n += c.grid->t.size()*4;
  }
  return n;
}

void cmd::SwapSprite::onFireNotifications()
{
  Sprite* s = get<Sprite>(m_swap->sprite);
  if (!s || !s->document() || m_swap->layers.empty()) return;
  DocumentEvent ev(s->document());
  ev.sprite(s);
  ev.layer(s->folder()->getLastLayer());
  s->document()->notifyObservers<DocumentEvent&>(&DocumentObserver::onLayerRestacked, ev);
}

//////////////////////////////////////////////////////////////////////
// sync_tiles

SpriteSwapRef sync_tiles(Sprite* sprite, TileMode mode)
{
  if (!sprite) return nullptr;
  const PixelFormat format = sprite->pixelFormat();
  const color_t mask = sprite->transparentColor();
  const color_t none = (format == IMAGE_INDEXED ? mask: 0);

  std::vector<Item> items;
  std::set<CelData*> seen;
  bool any = false;
  for (Layer* l : sprite->folder()->getLayersList()) {
    if (!l->isTilemap()) continue;
    TilesetRef set = sprite->extra()->set(l->tileset());
    if (!set || set->tiles.empty() || set->tiles[0]->pixelFormat() != format || set->tiles[0]->maskColor() != mask) any = true;
    auto li = static_cast<LayerImage*>(l);
    for (auto it=li->getCelBegin(); it!=li->getCelEnd(); ++it) {
      CelData* d = (*it)->data();
      if (!seen.insert(d).second) continue;
      Item m;
      m.data = d;
      m.setId = l->tileset();
      m.layer = l;
      const TileGridRef& g = d->grid();
      m.dirty = (!g || g->image != d->image()->id() || g->version != d->image()->version() ||
                 (set && (g->w*set->tw != d->image()->width() || g->h*set->th != d->image()->height())));
      if (m.dirty || g->pos != d->position()) any = true;
      items.push_back(m);
    }
  }
  if (!any) return nullptr;

  SpriteSwapRef undo = std::make_shared<SpriteSwap>();
  undo->sprite = sprite->id();
  std::map<int, Work> works;
  for (Layer* l : sprite->folder()->getLayersList()) {
    if (!l->isTilemap() || works.count(l->tileset())) continue;
    Work& w = works[l->tileset()];
    TilesetRef set = sprite->extra()->set(l->tileset());
    w.set = (set ? std::make_shared<Tileset>(*set): std::make_shared<Tileset>());
    w.set->id = l->tileset();
    if (!set) w.changed = true;
    if (w.set->tiles.empty()) {
      w.set->tiles.push_back(empty_tile(*w.set, format, mask));
      w.changed = true;
    }
    if (w.set->tiles[0]->pixelFormat() != format || w.set->tiles[0]->maskColor() != mask) {
      for (size_t i=0; i<w.set->tiles.size(); ++i) {
        ImageRef& t = w.set->tiles[i];
        if (!i) { t = empty_tile(*w.set, format, mask); continue; }
        if (t->pixelFormat() == format) {
          t.reset(Image::createCopy(t.get()));
          if (format == IMAGE_INDEXED) {
            color_t from = set->tiles[i]->maskColor();
            for (int y=0; y<t->height(); ++y)
              for (int x=0; x<t->width(); ++x)
                if (t->getPixel(x, y) == from) t->putPixel(x, y, mask);
          }
        }
        else
          t.reset(render::convert_pixel_format(t.get(), nullptr, format, DitheringMethod::NONE,
                                               sprite->rgbMap(0), sprite->palette(0), false, mask));
        t->setMaskColor(mask);
      }
      w.changed = true;
    }
    w.load(format, mask);
  }

  // Which cells changed
  for (Item& m : items) {
    Work& w = works[m.setId];
    const Tileset& s = *w.set;
    const TileGridRef old = m.data->grid();
    if (!m.dirty) {
      m.grid = std::make_shared<TileGrid>(*old);
      m.grid->pos = m.data->position();
      for (uint32_t t : m.grid->t)
        if ((t & kTileId) < w.uses.size()) ++w.uses[t & kTileId];
      continue;
    }
    const Image* im = m.data->image();
    const gfx::Point p = m.data->position();
    int ox = (old ? mod(old->pos.x, s.tw): 0), oy = (old ? mod(old->pos.y, s.th): 0);
    int c0 = divf(p.x-ox, s.tw), r0 = divf(p.y-oy, s.th);
    int c1 = divf(p.x-ox+im->width()-1, s.tw), r1 = divf(p.y-oy+im->height()-1, s.th);
    m.grid = std::make_shared<TileGrid>();
    m.grid->w = c1-c0+1;
    m.grid->h = r1-r0+1;
    m.grid->pos = gfx::Point(ox+c0*s.tw, oy+r0*s.th);
    m.grid->t.assign(size_t(m.grid->w)*m.grid->h, 0);
    for (int j=0; j<m.grid->h; ++j)
      for (int i=0; i<m.grid->w; ++i) {
        int gx = m.grid->pos.x+i*s.tw, gy = m.grid->pos.y+j*s.th;
        uint32_t o = (old ? old->at(divf(gx-old->pos.x, s.tw), divf(gy-old->pos.y, s.th)): 0);
        if ((o & kTileId) >= w.px.size()) o = 0;
        Px px = pixels(im, gx-p.x, gy-p.y, s.tw, s.th, none);
        int n = j*m.grid->w+i;
        if (px == flipped(w.px[o & kTileId], s.tw, s.th, o)) {
          m.grid->t[n] = o;
          ++w.uses[o & kTileId];
        }
        else
          m.cells.push_back(Item::Cell { n, o, px });
      }
  }

  for (auto& kv : works) {
    Work& w = kv.second;
    const Tileset& s = *w.set;
    std::vector<std::pair<Item*, Item::Cell*>> cells;
    for (Item& m : items)
      if (m.setId == kv.first)
        for (auto& c : m.cells) cells.push_back(std::make_pair(&m, &c));
    if (cells.empty()) continue;

    bool manual = (mode == TileMode::Manual);
    if (manual) {
      // When almost everything changed (rotate, resize, new layer) it's not
      // someone drawing on a tile.
      size_t total = 0, first = 0;
      for (Item& m : items) if (m.setId == kv.first && m.dirty) {
        total += m.grid->t.size();
        if (!m.data->grid()) ++first;
      }
      if (first || (cells.size() > 8 && cells.size()*10 > total*8)) manual = false;
    }

    if (manual) {
      std::map<int, Px> edit;
      for (auto& c : cells) {
        int id = int(c.second->old & kTileId);
        if (!id) continue;      // nothing to draw on
        Px now = unflipped(c.second->px, s.tw, s.th, c.second->old);
        auto it = edit.find(id);
        if (it == edit.end()) edit[id] = now;
        else
          for (size_t k=0; k<now.size(); ++k)
            if (now[k] != w.px[id][k]) it->second[k] = now[k];
      }
      for (auto& e : edit) w.put(e.first, e.second, format, mask);
      for (auto& c : cells) {
        c.first->grid->t[c.second->i] = c.second->old;
        ++w.uses[c.second->old & kTileId];
      }
    }
    else {
      const Px blank(size_t(s.tw)*s.th, none);
      for (auto& c : cells) {
        uint32_t& cell = c.first->grid->t[c.second->i];
        if (c.second->px == blank) { cell = 0; continue; }
        uint32_t t = w.find(c.second->px);
        if (!t) {
          uint32_t id = c.second->old & kTileId;
          if (mode == TileMode::Auto && id && !w.uses[id]) {
            w.put(id, unflipped(c.second->px, s.tw, s.th, c.second->old), format, mask);
            t = c.second->old;
          }
          else {
            t = uint32_t(w.px.size());
            w.put(int(t), c.second->px, format, mask);
          }
        }
        cell = t;
        ++w.uses[t & kTileId];
      }
    }
  }

  // The image of each cel, from its tiles
  for (Item& m : items) {
    Work& w = works[m.setId];
    const Tileset& s = *w.set;
    bool redo = m.dirty;
    if (!redo && !w.updated.empty())
      for (uint32_t t : m.grid->t)
        if (w.updated.count(int(t & kTileId))) { redo = true; break; }
    const TileGridRef old = m.data->grid();
    if (!redo) {
      if (old->pos != m.data->position()) {
        undo->keep(m.data);
        m.data->setGrid(m.grid);
      }
      continue;
    }
    // Without empty borders
    int a = m.grid->w, b = m.grid->h, c = -1, d = -1;
    for (int j=0; j<m.grid->h; ++j)
      for (int i=0; i<m.grid->w; ++i)
        if (m.grid->at(i, j) & kTileId) { a = std::min(a, i); b = std::min(b, j); c = std::max(c, i); d = std::max(d, j); }
    if (c < 0) a = b = c = d = 0;
    if (a || b || c+1 < m.grid->w || d+1 < m.grid->h) {
      auto g = std::make_shared<TileGrid>();
      g->w = c-a+1;
      g->h = d-b+1;
      g->pos = gfx::Point(m.grid->pos.x+a*s.tw, m.grid->pos.y+b*s.th);
      for (int j=b; j<=d; ++j)
        for (int i=a; i<=c; ++i) g->t.push_back(m.grid->at(i, j));
      m.grid = g;
    }
    ImageRef im = render_tile_grid(*m.grid, s, format, mask);
    const Image* now = m.data->image();
    if (m.data->position() == m.grid->pos && now->width() == im->width() && now->height() == im->height() &&
        now->pixelFormat() == format &&
        pixels(now, 0, 0, im->width(), im->height(), none) == pixels(im.get(), 0, 0, im->width(), im->height(), none))
      im = m.data->imageRef();
    m.grid->image = im->id();
    m.grid->version = im->version();
    undo->keep(m.data);
    m.data->setImage(im);
    m.data->setPosition(m.grid->pos);
    m.data->setGrid(m.grid);
  }

  for (auto& kv : works)
    if (kv.second.changed) {
      auto e = std::make_shared<SpriteExtra>(*sprite->extra());
      if (!undo->extra) undo->extra = sprite->extra();
      bool found = false;
      for (auto& t : e->sets)
        if (t->id == kv.first) { t = kv.second.set; found = true; }
      if (!found) e->sets.push_back(kv.second.set);
      sprite->setExtra(e);
    }
  if (undo->cels.empty() && !undo->extra) return nullptr;
  return undo;
}

} // namespace app
