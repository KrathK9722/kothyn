// Arquivo do LibreSprite modificado para o editor de sprites do Kothyn em 12/2026. O que mudou: ../mudancas-no-libresprite.diff
// Aseprite    | Copyright (C) 2001-2016 David Capello
// LibreSprite | Copyright (C) 2021-2026 LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/context.h"
#include "app/document.h"
#include "app/file/file.h"
#include "app/file/file_format.h"
#include "app/file/format_options.h"
#include "app/tiles.h"
#include "base/cfile.h"
#include "base/exception.h"
#include "base/file_handle.h"
#include "base/path.h"
#include "doc/doc.h"
#include "ui/alert.h"
#include "zlib.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>

#define ASE_FILE_MAGIC                      0xA5E0
#define ASE_FILE_FRAME_MAGIC                0xF1FA

#define ASE_FILE_FLAG_LAYER_WITH_OPACITY     1
#define ASE_FILE_FLAG_COMPOSITE_GROUPS       2
#define ASE_FILE_FLAG_LAYER_WITH_UUID        4

#define ASE_FILE_CHUNK_FLI_COLOR2           4
#define ASE_FILE_CHUNK_FLI_COLOR            11

#define ASE_FILE_CHUNK_LAYER                0x2004
#define ASE_FILE_CHUNK_CEL                  0x2005
#define ASE_FILE_CHUNK_CEL_EXTRA            0x2006
#define ASE_FILE_CHUNK_COLOR_PROFILE        0x2007
#define ASE_FILE_CHUNK_EXTERNAL_FILE        0x2008
#define ASE_FILE_CHUNK_MASK                 0x2016
#define ASE_FILE_CHUNK_PATH                 0x2017
#define ASE_FILE_CHUNK_TAGS                 0x2018
#define ASE_FILE_CHUNK_PALETTE              0x2019
#define ASE_FILE_CHUNK_USER_DATA            0x2020
#define ASE_FILE_CHUNK_SLICES               0x2021 // Deprecated chunk (used on dev versions only between v1.2-beta7 and v1.2-beta8)
#define ASE_FILE_CHUNK_SLICE                0x2022
#define ASE_FILE_CHUNK_TILESET              0x2023

#define ASE_FILE_RAW_CEL                    0
#define ASE_FILE_LINK_CEL                   1
#define ASE_FILE_COMPRESSED_CEL             2
#define ASE_FILE_COMPRESSED_TILEMAP         3

#define ASE_LAYER_FLAG_VISIBLE              1
#define ASE_LAYER_FLAG_EDITABLE             2
#define ASE_LAYER_FLAG_LOCK_MOVEMENT        4
#define ASE_LAYER_FLAG_BACKGROUND           8
#define ASE_LAYER_FLAG_PREFER_LINKED_CELS   16

#define ASE_PALETTE_FLAG_HAS_NAME           1

#define ASE_USER_DATA_FLAG_HAS_TEXT         1
#define ASE_USER_DATA_FLAG_HAS_COLOR        2
#define ASE_USER_DATA_FLAG_HAS_PROPERTIES   4

namespace app {

using namespace base;

struct ASE_Header {
  long pos;

  uint32_t size;
  uint16_t magic;
  uint16_t frames;
  uint16_t width;
  uint16_t height;
  uint16_t depth;
  uint32_t flags;
  uint16_t speed;       // Deprecated, use "duration" of FrameHeader
  uint32_t next;
  uint32_t frit;
  uint8_t transparent_index;
  uint8_t ignore[3];
  uint16_t ncolors;
  std::string extra;    // pixel ratio and grid, as they came
};

struct ASE_FrameHeader {
  uint32_t size;
  uint16_t magic;
  uint16_t chunks;
  uint16_t duration;
};

struct ASE_Chunk {
  int type;
  int start;
};

static bool ase_file_read_header(FILE* f, ASE_Header* header);
static void ase_file_prepare_header(FILE* f, ASE_Header* header, const Sprite* sprite);
static void ase_file_write_header(FILE* f, ASE_Header* header);
static void ase_file_write_header_filesize(FILE* f, ASE_Header* header);

static void ase_file_read_frame_header(FILE* f, ASE_FrameHeader* frame_header);
static void ase_file_prepare_frame_header(FILE* f, ASE_FrameHeader* frame_header);
static void ase_file_write_frame_header(FILE* f, ASE_FrameHeader* frame_header);

static void ase_file_write_layers(FILE* f, ASE_FrameHeader* frame_header, const LayerList& layers, const std::vector<int>& levels, bool uuid);
static void ase_file_write_cels(FILE* f, ASE_FrameHeader* frame_header, const Sprite* sprite, const LayerList& layers, frame_t frame);

static void ase_file_read_padding(FILE* f, int bytes);
static void ase_file_write_padding(FILE* f, int bytes);
static std::string ase_file_read_string(FILE* f);
static void ase_file_write_string(FILE* f, const std::string& string);

static void ase_file_write_start_chunk(FILE* f, ASE_FrameHeader* frame_header, int type, ASE_Chunk* chunk);
static void ase_file_write_close_chunk(FILE* f, ASE_Chunk* chunk);

static std::shared_ptr<Palette> ase_file_read_color_chunk(FILE* f, const Palette& prevPal, frame_t frame);
static std::shared_ptr<Palette> ase_file_read_color2_chunk(FILE* f, const Palette& prevPal, frame_t frame);
static std::shared_ptr<Palette> ase_file_read_palette_chunk(FILE* f, const Palette& prevPal, frame_t frame);
static void ase_file_write_color2_chunk(FILE* f, ASE_FrameHeader* frame_header, const Palette* pal);
static void ase_file_write_palette_chunk(FILE* f, ASE_FrameHeader* frame_header, const Palette* pal, int from, int to);
static Layer* ase_file_read_layer_chunk(FILE* f, ASE_Header* header, Sprite* sprite);
static void ase_file_write_layer_chunk(FILE* f, ASE_FrameHeader* frame_header, const Layer* layer, int level, bool uuid);
static Cel* ase_file_read_cel_chunk(FILE* f, Sprite* sprite, const LayerList& layers, frame_t frame, PixelFormat pixelFormat, FileOp* fop, ASE_Header* header, size_t chunk_end);
static void ase_file_write_cel_chunk(FILE* f, ASE_FrameHeader* frame_header, const Cel* cel, const LayerImage* layer, int layer_index, const Sprite* sprite);
static Mask* ase_file_read_mask_chunk(FILE* f);
#if 0
static void ase_file_write_mask_chunk(FILE* f, ASE_FrameHeader* frame_header, Mask* mask);
#endif
static std::vector<FrameTag*> ase_file_read_frame_tags_chunk(FILE* f, FrameTags* frameTags);
static void ase_file_write_frame_tags_chunk(FILE* f, ASE_FrameHeader* frame_header, const FrameTags* frameTags);
static void ase_file_read_user_data_chunk(FILE* f, UserData* userData, long chunk_end);
static void ase_file_write_user_data_chunk(FILE* f, ASE_FrameHeader* frame_header, const UserData* userData);
static std::shared_ptr<Tileset> ase_file_read_tileset_chunk(FILE* f, Sprite* sprite, long chunk_end, FileOp* fop, ASE_Header* header, bool* shifted);
static void ase_file_write_tileset_chunk(FILE* f, ASE_FrameHeader* frame_header, const Sprite* sprite, const Tileset* set);
static void ase_file_read_slice_chunk(FILE* f, long chunk_end, Slice* slice);
static void ase_file_write_slice_chunk(FILE* f, ASE_FrameHeader* frame_header, const Slice& slice);
static void ase_groups_after_children(LayerFolder* root, const LayerList& layers);
static void ase_file_order(const LayerList& flat, const std::vector<int>& levels, int from, int to, LayerList& out, std::vector<int>& outLevels);

class ChunkWriter {
public:
  ChunkWriter(FILE* f, ASE_FrameHeader* frame_header, int type) : m_file(f) {
    ase_file_write_start_chunk(m_file, frame_header, type, &m_chunk);
  }

  ~ChunkWriter() {
    ase_file_write_close_chunk(m_file, &m_chunk);
  }

private:
  FILE* m_file;
  ASE_Chunk m_chunk;
};

class AseFormat : public FileFormat {
  const char* onGetName() const override { return "ase"; }
  const char* onGetExtensions() const override { return "ase,aseprite"; }
  int onGetFlags() const override {
    return
      FILE_SUPPORT_LOAD |
      FILE_SUPPORT_SAVE |
      FILE_SUPPORT_RGB |
      FILE_SUPPORT_RGBA |
      FILE_SUPPORT_GRAY |
      FILE_SUPPORT_GRAYA |
      FILE_SUPPORT_INDEXED |
      FILE_SUPPORT_LAYERS |
      FILE_SUPPORT_FRAMES |
      FILE_SUPPORT_PALETTES |
      FILE_SUPPORT_FRAME_TAGS |
      FILE_SUPPORT_BIG_PALETTES |
      FILE_SUPPORT_PALETTE_WITH_ALPHA;
  }

  bool onLoad(FileOp* fop) override;
  bool onPostLoad(FileOp* fop) override;
  bool onSave(FileOp* fop) override;
  int listPriority() override {return -100;}
};

static FileFormat::Regular<AseFormat> ff{"ase"};

bool AseFormat::onLoad(FileOp* fop)
{
  FileHandle handle(open_file_with_exception(fop->filename(), "rb"));
  FILE* f = handle.get();
  bool ignore_old_color_chunks = false;

  ASE_Header header;
  if (!ase_file_read_header(f, &header)) {
    fop->setError("Error reading header\n");
    return false;
  }

  if (header.width == 0 || header.height == 0 ||
      header.width > kMaxFileImageDimension || header.height > kMaxFileImageDimension) {
    fop->setError("Invalid ASE file: bad width/height\n");
    return false;
  }

  // Create the new sprite
  std::unique_ptr<Sprite> sprite(new Sprite(header.depth == 32 ? IMAGE_RGB:
      header.depth == 16 ? IMAGE_GRAYSCALE: IMAGE_INDEXED,
      header.width, header.height, header.ncolors));

  // Set frames and speed
  sprite->setTotalFrames(frame_t(header.frames));
  sprite->setDurationForAllFrames(header.speed);

  // Set transparent entry
  sprite->setTransparentColor(header.transparent_index);

  // Prepare variables for layer chunks
  Cel* last_cel = nullptr;
  LayerList layers;             // in the order of the file
  auto extra = std::make_shared<SpriteExtra>();
  extra->header = header.extra;
  std::map<int, bool> shifted;  // tilesets where I've added the empty tile
  // Who receives the next user data chunk
  std::function<void(const UserData&)> user_data_target = [&](const UserData& d) { extra->data = d; };

  // Read frame by frame to end-of-file
  for (frame_t frame(0); frame<sprite->totalFrames(); ++frame) {
    // Start frame position
    int frame_pos = ftell(f);
    fop->setProgress((float)frame_pos / (float)header.size);

    // Read frame header
    ASE_FrameHeader frame_header;
    ase_file_read_frame_header(f, &frame_header);

    // Correct frame type
    if (frame_header.magic == ASE_FILE_FRAME_MAGIC) {
      // Use frame-duration field?
      if (frame_header.duration > 0)
        sprite->setFrameDuration(frame, frame_header.duration);

      // Read chunks
      for (int c=0; c<frame_header.chunks; c++) {
        /* start chunk position */
        int chunk_pos = ftell(f);
        fop->setProgress((float)chunk_pos / (float)header.size);

        // Read chunk information
        int chunk_size = fgetl(f);
        int chunk_type = fgetw(f);

        switch (chunk_type) {

          case ASE_FILE_CHUNK_FLI_COLOR:
          case ASE_FILE_CHUNK_FLI_COLOR2:
            if (!ignore_old_color_chunks) {
              Palette* prevPal = sprite->palette(frame);
              auto pal = chunk_type == ASE_FILE_CHUNK_FLI_COLOR
                ? ase_file_read_color_chunk(f, *prevPal, frame)
                : ase_file_read_color2_chunk(f, *prevPal, frame);
              if (prevPal->countDiff(*pal, NULL, NULL) > 0)
                sprite->setPalette(*pal, true);
            }
            break;

          case ASE_FILE_CHUNK_PALETTE: {
            Palette* prevPal = sprite->palette(frame);
            auto pal = ase_file_read_palette_chunk(f, *prevPal, frame);

            if (prevPal->countDiff(*pal, NULL, NULL) > 0)
              sprite->setPalette(*pal, true);

            ignore_old_color_chunks = true;
            break;
          }

          case ASE_FILE_CHUNK_LAYER: {
            Layer* layer = ase_file_read_layer_chunk(f, &header, sprite.get());
            layers.push_back(layer);
            user_data_target = [layer](const UserData& d) { layer->setUserData(d); };
            break;
          }

          case ASE_FILE_CHUNK_CEL: {
            sprite->setExtra(extra);
            last_cel =
              ase_file_read_cel_chunk(f, sprite.get(), layers, frame,
                                      sprite->pixelFormat(), fop, &header,
                                      chunk_pos+chunk_size);
            CelData* data = last_cel ? last_cel->data(): nullptr;
            user_data_target = [data](const UserData& d) { if (data) data->setUserData(d); };
            break;
          }

          case ASE_FILE_CHUNK_CEL_EXTRA: {
            std::vector<uint32_t> b(5);
            for (auto& v : b) v = fgetl(f);
            if (last_cel && (b[0] & 1)) {
              b.erase(b.begin());
              last_cel->data()->setPrecise(b);
            }
            break;
          }

          case ASE_FILE_CHUNK_TILESET: {
            bool sh = false;
            auto set = ase_file_read_tileset_chunk(f, sprite.get(), chunk_pos+chunk_size, fop, &header, &sh);
            if (set) {
              shifted[set->id] = sh;
              extra->sets.push_back(set);
              // First the data of the tileset, then the data of each tile
              int n = -1, first = (sh ? 1: 0);
              user_data_target = [set, n, first](const UserData& d) mutable {
                if (n < 0) set->data = d;
                else if (n+first < int(set->tiles.size())) {
                  set->tileData.resize(set->tiles.size());
                  set->tileData[n+first] = d;
                }
                ++n;
              };
            }
            break;
          }

          case ASE_FILE_CHUNK_SLICE: {
            Slice slice;
            slice.id = int(extra->slices.size()) + 1;
            ase_file_read_slice_chunk(f, chunk_pos+chunk_size, &slice);
            extra->slices.push_back(slice);
            size_t i = extra->slices.size()-1;
            user_data_target = [extra, i](const UserData& d) { extra->slices[i].data = d; };
            break;
          }

          case ASE_FILE_CHUNK_MASK: {
            Mask* mask = ase_file_read_mask_chunk(f);
            if (mask)
              delete mask;      // TODO add the mask in some place?
            else
              fop->setError("Warning: error loading a mask chunk\n");
            break;
          }

          case ASE_FILE_CHUNK_PATH:
            // Ignore
            break;

          case ASE_FILE_CHUNK_TAGS:
          {
            std::vector<FrameTag*> tags = ase_file_read_frame_tags_chunk(f, &sprite->frameTags());
            size_t i = 0;
            user_data_target = [tags, i](const UserData& d) mutable {
              if (i < tags.size()) {
                tags[i]->setUserData(d);
                if (doc::rgba_geta(d.color())) tags[i]->setColor(d.color());
              }
              ++i;
            };
            break;
          }

          case ASE_FILE_CHUNK_USER_DATA: {
            UserData userData;
            ase_file_read_user_data_chunk(f, &userData, chunk_pos+chunk_size);
            user_data_target(userData);
            break;
          }

          // Kept as they came, to be written again
          case ASE_FILE_CHUNK_COLOR_PROFILE:
          case ASE_FILE_CHUNK_EXTERNAL_FILE: {
            if (chunk_size > 6 && chunk_size < 64*1024*1024) {
              std::string b(chunk_size-6, 0);
              b.resize(fread(&b[0], 1, b.size(), f));
              extra->raw.push_back(std::make_pair(chunk_type, b));
            }
            break;
          }

          default:
            fop->setError("Warning: Unsupported chunk type %d (skipping)\n", chunk_type);
            break;
        }

        // Skip chunk size
        fseek(f, chunk_pos+chunk_size, SEEK_SET);
      }
    }

    // Skip frame size
    fseek(f, frame_pos+frame_header.size, SEEK_SET);

    // Just one frame?
    if (fop->isOneFrame())
      break;

    if (fop->isStop())
      break;
  }

  ase_groups_after_children(sprite->folder(), layers);
  sprite->setExtra(extra);

  fop->createDocument(sprite.get());
  // cppcheck-suppress ignoredReturnValue ; releasing ownership is the
  // point, sprite is now owned by the Document created above.
  sprite.release();

  if (ferror(f)) {
    fop->setError("Error reading file.\n");
    return false;
  }
  else {
    return true;
  }
}

bool AseFormat::onPostLoad(FileOp* fop)
{
  return true;
}

bool AseFormat::onSave(FileOp* fop)
{
  const Sprite* sprite = fop->document()->sprite();
  FileHandle handle(open_file_with_exception(fop->filename(), "wb"));
  FILE* f = handle.get();

  // Layers in the order of the file (a group before its children)
  LayerList layers;
  std::vector<int> levels;
  {
    const LayerList& flat = sprite->folder()->getLayersList();
    std::vector<int> v = layer_levels(flat);
    ase_file_order(flat, v, 0, int(flat.size()), layers, levels);
  }
  bool uuid = false;
  for (const Layer* layer : layers)
    if (layer->uuid().size() == 16) uuid = true;

  // Write the header
  ASE_Header header;
  ase_file_prepare_header(f, &header, sprite);
  for (const Layer* layer : layers)
    if (layer->isGroup()) header.flags |= ASE_FILE_FLAG_COMPOSITE_GROUPS;
  if (uuid) header.flags |= ASE_FILE_FLAG_LAYER_WITH_UUID;
  ase_file_write_header(f, &header);

  bool require_new_palette_chunk = false;
  for (auto& pal : sprite->getPalettes()) {
    if (pal->size() != 256 || pal->hasAlpha()) {
      require_new_palette_chunk = true;
      break;
    }
  }

  // Write frames
  for (frame_t frame(0); frame<sprite->totalFrames(); ++frame) {
    // Prepare the frame header
    ASE_FrameHeader frame_header;
    ase_file_prepare_frame_header(f, &frame_header);

    // Frame duration
    frame_header.duration = sprite->frameDuration(frame);

    if (frame == 0) {
      for (const auto& raw : sprite->extra()->raw) {
        ChunkWriter chunk(f, &frame_header, raw.first);
        fwrite(raw.second.data(), 1, raw.second.size(), f);
      }
    }

    // is the first frame or did the palette change?
    auto pal = sprite->palette(frame);
    int palFrom = 0, palTo = pal->size()-1;
    if ((frame == 0 ||
         sprite->palette(frame-1)->countDiff(*pal, &palFrom, &palTo) > 0)) {
      // Write new palette chunk
      if (require_new_palette_chunk) {
        ase_file_write_palette_chunk(f, &frame_header,
                                     pal, palFrom, palTo);
      }

      // Write color chunk for backward compatibility only
      ase_file_write_color2_chunk(f, &frame_header, pal);
    }

    // Write extra chunks in the first frame
    if (frame == 0) {
      if (!sprite->extra()->data.isEmpty())
        ase_file_write_user_data_chunk(f, &frame_header, &sprite->extra()->data);

      // Writer frame tags
      if (sprite->frameTags().size() > 0) {
        ase_file_write_frame_tags_chunk(f, &frame_header, &sprite->frameTags());
        for (const FrameTag* tag : sprite->frameTags()) {
          UserData d = tag->userData();
          d.setColor(tag->color());
          ase_file_write_user_data_chunk(f, &frame_header, &d);
        }
      }

      for (const auto& set : sprite->extra()->sets) {
        ase_file_write_tileset_chunk(f, &frame_header, sprite, set.get());
        bool any = false;
        for (const auto& d : set->tileData) if (!d.isEmpty()) any = true;
        if (any || !set->data.isEmpty())
          ase_file_write_user_data_chunk(f, &frame_header, &set->data);
        if (any)
          for (size_t i=0; i<set->tiles.size(); ++i) {
            UserData d;
            if (i < set->tileData.size()) d = set->tileData[i];
            ase_file_write_user_data_chunk(f, &frame_header, &d);
          }
      }

      // Write layer chunks
      ase_file_write_layers(f, &frame_header, layers, levels, uuid);

      for (const auto& slice : sprite->extra()->slices) {
        ase_file_write_slice_chunk(f, &frame_header, slice);
        if (!slice.data.isEmpty())
          ase_file_write_user_data_chunk(f, &frame_header, &slice.data);
      }
    }

    // Write cel chunks
    ase_file_write_cels(f, &frame_header, sprite, layers, frame);

    // Write the frame header
    ase_file_write_frame_header(f, &frame_header);

    // Progress
    if (sprite->totalFrames() > 1)
      fop->setProgress(float(frame+1) / float(sprite->totalFrames()));

    if (fop->isStop())
      break;
  }

  // Write the missing field (filesize) of the header.
  ase_file_write_header_filesize(f, &header);

  if (ferror(f)) {
    fop->setError("Error writing file.\n");
    return false;
  }
  else {
    return true;
  }
}

static bool ase_file_read_header(FILE* f, ASE_Header* header)
{
  header->pos = ftell(f);

  header->size  = fgetl(f);
  header->magic = fgetw(f);
  if (header->magic != ASE_FILE_MAGIC)
    return false;

  header->frames     = fgetw(f);
  header->width      = fgetw(f);
  header->height     = fgetw(f);
  header->depth      = fgetw(f);
  header->flags      = fgetl(f);
  header->speed      = fgetw(f);
  header->next       = fgetl(f);
  header->frit       = fgetl(f);
  header->transparent_index = fgetc(f);
  header->ignore[0]  = fgetc(f);
  header->ignore[1]  = fgetc(f);
  header->ignore[2]  = fgetc(f);
  header->ncolors    = fgetw(f);
  if (header->ncolors == 0)     // 0 means 256 (old .ase files)
    header->ncolors = 256;
  header->extra.resize(10);
  if (fread(&header->extra[0], 1, 10, f) != 10) header->extra.clear();

  fseek(f, header->pos+128, SEEK_SET);
  return true;
}

static void ase_file_prepare_header(FILE* f, ASE_Header* header, const Sprite* sprite)
{
  header->pos = ftell(f);

  header->size = 0;
  header->magic = ASE_FILE_MAGIC;
  header->frames = sprite->totalFrames();
  header->width = sprite->width();
  header->height = sprite->height();
  header->depth = (sprite->pixelFormat() == IMAGE_RGB ? 32:
                   sprite->pixelFormat() == IMAGE_GRAYSCALE ? 16:
                   sprite->pixelFormat() == IMAGE_INDEXED ? 8: 0);
  header->flags = ASE_FILE_FLAG_LAYER_WITH_OPACITY;
  header->speed = sprite->frameDuration(frame_t(0));
  header->next = 0;
  header->frit = 0;
  header->transparent_index = sprite->transparentColor();
  header->ignore[0] = 0;
  header->ignore[1] = 0;
  header->ignore[2] = 0;
  header->ncolors = sprite->palette(frame_t(0))->size();
  header->extra = sprite->extra()->header;
}

static void ase_file_write_header(FILE* f, ASE_Header* header)
{
  fseek(f, header->pos, SEEK_SET);

  fputl(header->size, f);
  fputw(header->magic, f);
  fputw(header->frames, f);
  fputw(header->width, f);
  fputw(header->height, f);
  fputw(header->depth, f);
  fputl(header->flags, f);
  fputw(header->speed, f);
  fputl(header->next, f);
  fputl(header->frit, f);
  fputc(header->transparent_index, f);
  fputc(header->ignore[0], f);
  fputc(header->ignore[1], f);
  fputc(header->ignore[2], f);
  fputw(header->ncolors, f);
  fwrite(header->extra.data(), 1, header->extra.size(), f);

  fseek(f, header->pos+128, SEEK_SET);
}

static void ase_file_write_header_filesize(FILE* f, ASE_Header* header)
{
  header->size = ftell(f)-header->pos;

  fseek(f, header->pos, SEEK_SET);
  fputl(header->size, f);

  fseek(f, header->pos+header->size, SEEK_SET);
}

static void ase_file_read_frame_header(FILE* f, ASE_FrameHeader* frame_header)
{
  frame_header->size = fgetl(f);
  frame_header->magic = fgetw(f);
  frame_header->chunks = fgetw(f);
  frame_header->duration = fgetw(f);
  ase_file_read_padding(f, 6);
}

static void ase_file_prepare_frame_header(FILE* f, ASE_FrameHeader* frame_header)
{
  int pos = ftell(f);

  frame_header->size = pos;
  frame_header->magic = ASE_FILE_FRAME_MAGIC;
  frame_header->chunks = 0;
  frame_header->duration = 0;

  fseek(f, pos+16, SEEK_SET);
}

static void ase_file_write_frame_header(FILE* f, ASE_FrameHeader* frame_header)
{
  int pos = frame_header->size;
  int end = ftell(f);

  frame_header->size = end-pos;

  fseek(f, pos, SEEK_SET);

  fputl(frame_header->size, f);
  fputw(frame_header->magic, f);
  fputw(frame_header->chunks, f);
  fputw(frame_header->duration, f);
  ase_file_write_padding(f, 6);

  fseek(f, end, SEEK_SET);
}

static void ase_file_write_layers(FILE* f, ASE_FrameHeader* frame_header, const LayerList& layers, const std::vector<int>& levels, bool uuid)
{
  for (size_t i=0; i<layers.size(); ++i) {
    ase_file_write_layer_chunk(f, frame_header, layers[i], levels[i], uuid);
    if (!layers[i]->userData().isEmpty())
      ase_file_write_user_data_chunk(f, frame_header, &layers[i]->userData());
  }
}

static void ase_file_write_cels(FILE* f, ASE_FrameHeader* frame_header, const Sprite* sprite, const LayerList& layers, frame_t frame)
{
  for (size_t i=0; i<layers.size(); ++i) {
    auto cel = layers[i]->cel(frame);
    if (!cel) continue;

    ase_file_write_cel_chunk(f, frame_header, cel.get(), static_cast<const LayerImage*>(layers[i]), int(i), sprite);

    if (cel->link()) continue;
    const auto& b = cel->data()->precise();
    if (b.size() == 4) {
      ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_CEL_EXTRA);
      fputl(1, f);
      for (uint32_t v : b) fputl(v, f);
      ase_file_write_padding(f, 16);
    }
    if (!cel->data()->userData().isEmpty())
      ase_file_write_user_data_chunk(f, frame_header, &cel->data()->userData());
  }
}

static void ase_file_read_padding(FILE* f, int bytes)
{
  for (int c=0; c<bytes; c++)
    fgetc(f);
}

static void ase_file_write_padding(FILE* f, int bytes)
{
  for (int c=0; c<bytes; c++)
    fputc(0, f);
}

static std::string ase_file_read_string(FILE* f)
{
  int length = fgetw(f);
  if (length == EOF)
    return "";

  std::string string;
  string.reserve(length+1);

  for (int c=0; c<length; c++)
    string.push_back(fgetc(f));

  return string;
}

static void ase_file_write_string(FILE* f, const std::string& string)
{
  fputw(string.size(), f);

  for (size_t c=0; c<string.size(); ++c)
    fputc(string[c], f);
}

static void ase_file_write_start_chunk(FILE* f, ASE_FrameHeader* frame_header, int type, ASE_Chunk* chunk)
{
  frame_header->chunks++;

  chunk->type = type;
  chunk->start = ftell(f);

  fseek(f, chunk->start+6, SEEK_SET);
}

static void ase_file_write_close_chunk(FILE* f, ASE_Chunk* chunk)
{
  int chunk_end = ftell(f);
  int chunk_size = chunk_end - chunk->start;

  fseek(f, chunk->start, SEEK_SET);
  fputl(chunk_size, f);
  fputw(chunk->type, f);
  fseek(f, chunk_end, SEEK_SET);
}

static std::shared_ptr<Palette> ase_file_read_color_chunk(FILE* f, const Palette& prevPal, frame_t frame)
{
  int i, c, r, g, b, packets, skip, size;
  auto pal = prevPal.clone();
  pal->setFrame(frame);

  packets = fgetw(f);   // Number of packets
  skip = 0;

  // Read all packets
  for (i=0; i<packets; i++) {
    skip += fgetc(f);
    size = fgetc(f);
    if (!size) size = 256;

    for (c=skip; c<skip+size; c++) {
      r = fgetc(f);
      g = fgetc(f);
      b = fgetc(f);
      pal->setEntry(c, rgba(scale_6bits_to_8bits(r),
                            scale_6bits_to_8bits(g),
                            scale_6bits_to_8bits(b), 255));
    }
  }

  return pal;
}

static std::shared_ptr<Palette> ase_file_read_color2_chunk(FILE* f, const Palette& prevPal, frame_t frame)
{
  int i, c, r, g, b, packets, skip, size;
  auto pal = prevPal.clone();
  pal->setFrame(frame);

  packets = fgetw(f);   // Number of packets
  skip = 0;

  // Read all packets
  for (i=0; i<packets; i++) {
    skip += fgetc(f);
    size = fgetc(f);
    if (!size) size = 256;

    for (c=skip; c<skip+size; c++) {
      r = fgetc(f);
      g = fgetc(f);
      b = fgetc(f);
      pal->setEntry(c, rgba(r, g, b, 255));
    }
  }

  return pal;
}

static std::shared_ptr<Palette> ase_file_read_palette_chunk(FILE* f, const Palette& prevPal, frame_t frame)
{
  auto pal = prevPal.clone();
  pal->setFrame(frame);

  int newSize = fgetl(f);
  int from = fgetl(f);
  int to = fgetl(f);
  ase_file_read_padding(f, 8);

  // newSize/from/to are raw 32-bit fields with no format-level upper bound.
  // Palette::setEntry() below is bounds-checked so this loop can't corrupt
  // memory either way, but an oversized newSize is still a multi-GB
  // resize() attempt, and an oversized `to` is a CPU-exhaustion DoS
  // (reading past real EOF for up to ~2 billion iterations). Cap both to a
  // sane ceiling.
  constexpr int kMaxPaletteSize = 65536;
  if (newSize < 0 || newSize > kMaxPaletteSize)
    newSize = 0;
  if (newSize > 0)
    pal->resize(newSize);

  if (from < 0)
    from = 0;
  if (to > kMaxPaletteSize - 1)
    to = kMaxPaletteSize - 1;

  for (int c=from; c<=to; ++c) {
    int flags = fgetw(f);
    int r = fgetc(f);
    int g = fgetc(f);
    int b = fgetc(f);
    int a = fgetc(f);
    pal->setEntry(c, rgba(r, g, b, a));

    // Skip name
    if (flags & ASE_PALETTE_FLAG_HAS_NAME) {
      std::string name = ase_file_read_string(f);
      // Ignore color entry name
    }
  }

  return pal;
}

static void ase_file_write_color2_chunk(FILE* f, ASE_FrameHeader* frame_header, const Palette* pal)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_FLI_COLOR2);
  int c, color;

  fputw(1, f);                  // Number of packets

  // First packet
  fputc(0, f);                                   // skip 0 colors
  fputc(pal->size() == 256 ? 0: pal->size(), f); // number of colors
  for (c=0; c<pal->size(); c++) {
    color = pal->getEntry(c);
    fputc(rgba_getr(color), f);
    fputc(rgba_getg(color), f);
    fputc(rgba_getb(color), f);
  }
}

static void ase_file_write_palette_chunk(FILE* f, ASE_FrameHeader* frame_header, const Palette* pal, int from, int to)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_PALETTE);

  fputl(pal->size(), f);
  fputl(from, f);
  fputl(to, f);
  ase_file_write_padding(f, 8);

  for (int c=from; c<=to; ++c) {
    color_t color = pal->getEntry(c);
    fputw(0, f);                // Entry flags (without name)
    fputc(rgba_getr(color), f);
    fputc(rgba_getg(color), f);
    fputc(rgba_getb(color), f);
    fputc(rgba_geta(color), f);
  }
}

static Layer* ase_file_read_layer_chunk(FILE* f, ASE_Header* header, Sprite* sprite)
{
  int flags = fgetw(f);
  int layer_type = fgetw(f);
  int child_level = fgetw(f);
  fgetw(f);                     // default width
  fgetw(f);                     // default height
  int blendmode = fgetw(f);     // blend mode
  int opacity = fgetc(f);       // opacity

  ase_file_read_padding(f, 3);
  std::string name = ase_file_read_string(f);

  LayerImage* layer = new LayerImage(sprite);
  layer->setKind(layer_type == 1 ? LayerKind::Group:
                 layer_type == 2 ? LayerKind::Tilemap: LayerKind::Image);
  if (layer_type == 2)
    layer->setTileset(fgetl(f));
  if (header->flags & ASE_FILE_FLAG_LAYER_WITH_UUID) {
    std::string id(16, 0);
    if (fread(&id[0], 1, 16, f) == 16)
      layer->setUuid(id);
  }

  // Only transparent layers can have blend mode and opacity
  if (!(flags & ASE_LAYER_FLAG_BACKGROUND) &&
      (layer_type != 1 || (header->flags & ASE_FILE_FLAG_COMPOSITE_GROUPS))) {
    if (blendmode >= 0 && blendmode <= int(BlendMode::DIVIDE))
      layer->setBlendMode((BlendMode)blendmode);
    if (header->flags & ASE_FILE_FLAG_LAYER_WITH_OPACITY)
      layer->setOpacity(opacity);
  }

  layer->setFlags(static_cast<LayerFlags>(flags));
  layer->setName(name);
  layer->setLevel(child_level > 255 ? 0: child_level);
  sprite->folder()->addLayer(layer);
  return layer;
}

static void ase_file_write_layer_chunk(FILE* f, ASE_FrameHeader* frame_header, const Layer* layer, int level, bool uuid)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_LAYER);
  const LayerImage* image = static_cast<const LayerImage*>(layer);

  fputw(static_cast<int>(layer->flags()), f);
  fputw(static_cast<int>(layer->kind()), f);
  fputw(level, f);

  // Default width & height, and blend mode
  fputw(0, f);
  fputw(0, f);
  fputw((int)image->blendMode(), f);
  fputc(image->opacity(), f);
  ase_file_write_padding(f, 3);
  ase_file_write_string(f, layer->name());

  if (layer->isTilemap())
    fputl(layer->tileset(), f);

  if (uuid) {
    std::string id = layer->uuid();
    if (id.size() != 16) {      // a new layer in a file that uses them
      id.assign(16, 0);
      for (char& c : id) c = char(rand() >> 7);
    }
    fwrite(id.data(), 1, 16, f);
  }
}

// The file says the group before its children, and here it goes after.
static void ase_groups_after_children(LayerFolder* root, const LayerList& layers)
{
  LayerList out;
  std::vector<std::pair<int, Layer*>> open;
  auto close = [&](int level) {
    while (!open.empty() && open.back().first >= level) {
      out.push_back(open.back().second);
      open.pop_back();
    }
  };
  for (Layer* layer : layers) {
    int level = std::min(layer->rawLevel(), open.empty() ? 0: open.back().first+1);
    close(level);
    layer->setLevel(level);
    if (layer->isGroup())
      open.push_back(std::make_pair(level, layer));
    else
      out.push_back(layer);
  }
  close(0);
  for (Layer* layer : out) root->removeLayer(layer);
  for (Layer* layer : out) root->addLayer(layer);
}

static void ase_file_order(const LayerList& flat, const std::vector<int>& levels, int from, int to, LayerList& out, std::vector<int>& outLevels)
{
  for (int i=from; i<to; ++i) {
    int level = levels[from], j = i;
    for (int k=i; k<to; ++k) level = std::min(level, levels[k]);
    while (j < to && levels[j] > level) ++j;
    if (j >= to) j = to-1;
    out.push_back(flat[j]);
    outLevels.push_back(levels[j]);
    if (j > i)
      ase_file_order(flat, levels, i, j, out, outLevels);
    i = j;
  }
}

//////////////////////////////////////////////////////////////////////
// Pixel I/O
//////////////////////////////////////////////////////////////////////

template<typename ImageTraits>
class PixelIO {
public:
  typename ImageTraits::pixel_t read_pixel(FILE* f);
  void write_pixel(FILE* f, typename ImageTraits::pixel_t c);
  void read_scanline(typename ImageTraits::address_t address, int w, uint8_t* buffer);
  void write_scanline(typename ImageTraits::address_t address, int w, uint8_t* buffer);
};

template<>
class PixelIO<RgbTraits> {
  int r, g, b, a;
public:
  RgbTraits::pixel_t read_pixel(FILE* f) {
    r = fgetc(f);
    g = fgetc(f);
    b = fgetc(f);
    a = fgetc(f);
    return rgba(r, g, b, a);
  }
  void write_pixel(FILE* f, RgbTraits::pixel_t c) {
    fputc(rgba_getr(c), f);
    fputc(rgba_getg(c), f);
    fputc(rgba_getb(c), f);
    fputc(rgba_geta(c), f);
  }
  void read_scanline(RgbTraits::address_t address, int w, uint8_t* buffer)
  {
    for (int x=0; x<w; ++x) {
      r = *(buffer++);
      g = *(buffer++);
      b = *(buffer++);
      a = *(buffer++);
      *(address++) = rgba(r, g, b, a);
    }
  }
  void write_scanline(RgbTraits::address_t address, int w, uint8_t* buffer)
  {
    for (int x=0; x<w; ++x) {
      *(buffer++) = rgba_getr(*address);
      *(buffer++) = rgba_getg(*address);
      *(buffer++) = rgba_getb(*address);
      *(buffer++) = rgba_geta(*address);
      ++address;
    }
  }
};

template<>
class PixelIO<GrayscaleTraits> {
  int k, a;
public:
  GrayscaleTraits::pixel_t read_pixel(FILE* f) {
    k = fgetc(f);
    a = fgetc(f);
    return graya(k, a);
  }
  void write_pixel(FILE* f, GrayscaleTraits::pixel_t c) {
    fputc(graya_getv(c), f);
    fputc(graya_geta(c), f);
  }
  void read_scanline(GrayscaleTraits::address_t address, int w, uint8_t* buffer)
  {
    for (int x=0; x<w; ++x) {
      k = *(buffer++);
      a = *(buffer++);
      *(address++) = graya(k, a);
    }
  }
  void write_scanline(GrayscaleTraits::address_t address, int w, uint8_t* buffer)
  {
    for (int x=0; x<w; ++x) {
      *(buffer++) = graya_getv(*address);
      *(buffer++) = graya_geta(*address);
      ++address;
    }
  }
};

template<>
class PixelIO<IndexedTraits> {
public:
  IndexedTraits::pixel_t read_pixel(FILE* f) {
    return fgetc(f);
  }
  void write_pixel(FILE* f, IndexedTraits::pixel_t c) {
    fputc(c, f);
  }
  void read_scanline(IndexedTraits::address_t address, int w, uint8_t* buffer)
  {
    memcpy(address, buffer, w);
  }
  void write_scanline(IndexedTraits::address_t address, int w, uint8_t* buffer)
  {
    memcpy(buffer, address, w);
  }
};

//////////////////////////////////////////////////////////////////////
// Raw Image
//////////////////////////////////////////////////////////////////////

template<typename ImageTraits>
static void read_raw_image(FILE* f, Image* image, FileOp* fop, ASE_Header* header)
{
  PixelIO<ImageTraits> pixel_io;
  int x, y;

  for (y=0; y<image->height(); y++) {
    for (x=0; x<image->width(); x++)
      put_pixel_fast<ImageTraits>(image, x, y, pixel_io.read_pixel(f));

    fop->setProgress((float)ftell(f) / (float)header->size);
  }
}

template<typename ImageTraits>
static void write_raw_image(FILE* f, const Image* image)
{
  PixelIO<ImageTraits> pixel_io;
  int x, y;

  for (y=0; y<image->height(); y++)
    for (x=0; x<image->width(); x++)
      pixel_io.write_pixel(f, get_pixel_fast<ImageTraits>(image, x, y));
}

//////////////////////////////////////////////////////////////////////
// Compressed Image
//////////////////////////////////////////////////////////////////////

template<typename ImageTraits>
static void read_compressed_image(FILE* f, Image* image, size_t chunk_end, FileOp* fop, ASE_Header* header)
{
  PixelIO<ImageTraits> pixel_io;
  z_stream zstream;
  int y, err;

  zstream.zalloc = (alloc_func)0;
  zstream.zfree  = (free_func)0;
  zstream.opaque = (voidpf)0;

  err = inflateInit(&zstream);
  if (err != Z_OK)
    throw base::Exception("ZLib error %d in inflateInit().", err);

  std::vector<uint8_t> scanline(ImageTraits::getRowStrideBytes(image->width()));
  std::vector<uint8_t> uncompressed(static_cast<long>(image->height()) * ImageTraits::getRowStrideBytes(image->width()));
  std::vector<uint8_t> compressed(4096);
  int uncompressed_offset = 0;

  while (true) {
    size_t input_bytes;

    // chunk_size (hence chunk_end) is attacker-controlled and can
    // understate the bytes the cel header itself already consumed - if
    // ftell() has already passed chunk_end, `chunk_end - ftell(f)` below
    // would wrap around (unsigned - larger value) into a huge input_bytes,
    // reading the rest of the file into a fixed 4096-byte buffer. Bail out
    // first instead.
    if (static_cast<long>(chunk_end) <= ftell(f))
      break;

    if (ftell(f)+compressed.size() > chunk_end) {
      input_bytes = chunk_end - ftell(f); // Remaining bytes
      ASSERT(input_bytes < compressed.size());

      if (input_bytes == 0)
        break;                  // Done, we consumed all chunk
    }
    else
      input_bytes = compressed.size();

    size_t bytes_read = fread(&compressed[0], 1, input_bytes, f);
    // A chunk_size that overstates the bytes actually left in the file
    // (attacker-controlled) would otherwise spin forever here: once ftell()
    // stops advancing at real EOF, input_bytes never reaches 0 even though
    // fread() keeps returning 0 bytes every iteration. Bail out instead.
    if (bytes_read == 0)
      break;
    zstream.next_in = reinterpret_cast<Bytef*>(&compressed[0]);
    zstream.avail_in = bytes_read;

    do {
      zstream.next_out = reinterpret_cast<Bytef*>(&scanline[0]);
      zstream.avail_out = scanline.size();

      err = inflate(&zstream, Z_NO_FLUSH);
      if (err != Z_OK && err != Z_STREAM_END && err != Z_BUF_ERROR)
        throw base::Exception("ZLib error %d in inflate().", err);

      size_t uncompressed_bytes = scanline.size() - zstream.avail_out;
      if (uncompressed_bytes > 0) {
        if (uncompressed_offset+uncompressed_bytes > uncompressed.size())
          throw base::Exception("Bad compressed image.");

        std::copy(scanline.begin(), scanline.begin()+uncompressed_bytes,
                  uncompressed.begin()+uncompressed_offset);

        uncompressed_offset += uncompressed_bytes;
      }
    } while (zstream.avail_out == 0);

    fop->setProgress((float)ftell(f) / (float)header->size);
  }

  uncompressed_offset = 0;
  for (y=0; y<image->height(); y++) {
    typename ImageTraits::address_t address =
      (typename ImageTraits::address_t)image->getPixelAddress(0, y);

    pixel_io.read_scanline(address, image->width(), &uncompressed[uncompressed_offset]);

    uncompressed_offset += ImageTraits::getRowStrideBytes(image->width());
  }

  err = inflateEnd(&zstream);
  if (err != Z_OK)
    throw base::Exception("ZLib error %d in inflateEnd().", err);
}

template<typename ImageTraits>
static void write_compressed_image(FILE* f, const Image* image)
{
  PixelIO<ImageTraits> pixel_io;
  z_stream zstream;
  int y, err;

  zstream.zalloc = (alloc_func)0;
  zstream.zfree  = (free_func)0;
  zstream.opaque = (voidpf)0;
  err = deflateInit(&zstream, Z_DEFAULT_COMPRESSION);
  if (err != Z_OK)
    throw base::Exception("ZLib error %d in deflateInit().", err);

  std::vector<uint8_t> scanline(ImageTraits::getRowStrideBytes(image->width()));
  std::vector<uint8_t> compressed(4096);

  for (y=0; y<image->height(); y++) {
    typename ImageTraits::address_t address =
      (typename ImageTraits::address_t)image->getPixelAddress(0, y);

    pixel_io.write_scanline(address, image->width(), &scanline[0]);

    zstream.next_in = reinterpret_cast<Bytef*>(&scanline[0]);
    zstream.avail_in = scanline.size();
    int flush = (y == image->height()-1 ? Z_FINISH: Z_NO_FLUSH);

    do {
      zstream.next_out = reinterpret_cast<Bytef*>(&compressed[0]);
      zstream.avail_out = compressed.size();

      // Compress
      err = deflate(&zstream, flush);
      if (err != Z_OK && err != Z_STREAM_END && err != Z_BUF_ERROR)
        throw base::Exception("ZLib error %d in deflate().", err);

      int output_bytes = compressed.size() - zstream.avail_out;
      if (output_bytes > 0) {
        if ((fwrite(&compressed[0], 1, output_bytes, f) != (size_t)output_bytes)
            || ferror(f))
          throw base::Exception("Error writing compressed image pixels.\n");
      }
    } while (zstream.avail_out == 0);
  }

  err = deflateEnd(&zstream);
  if (err != Z_OK)
    throw base::Exception("ZLib error %d in deflateEnd().", err);
}

//////////////////////////////////////////////////////////////////////
// Cel Chunk
//////////////////////////////////////////////////////////////////////

static std::string ase_inflate(const std::string& in, size_t size)
{
  std::string out(size, 0);
  z_stream z;
  memset(&z, 0, sizeof(z));
  if (inflateInit(&z) != Z_OK)
    throw base::Exception("ZLib error in inflateInit().");
  z.next_in = (Bytef*)in.data();
  z.avail_in = in.size();
  z.next_out = (Bytef*)&out[0];
  z.avail_out = out.size();
  inflate(&z, Z_FINISH);
  inflateEnd(&z);
  return out;
}

static std::string ase_deflate(const std::string& in)
{
  uLongf n = compressBound(in.size());
  std::string out(n, 0);
  if (compress((Bytef*)&out[0], &n, (const Bytef*)in.data(), in.size()) != Z_OK)
    throw base::Exception("ZLib error in compress().");
  out.resize(n);
  return out;
}

static std::string ase_read_rest(FILE* f, long chunk_end)
{
  long n = chunk_end - ftell(f);
  if (n <= 0 || n > 512*1024*1024) return "";
  std::string b(n, 0);
  b.resize(fread(&b[0], 1, n, f));
  return b;
}

static Cel* ase_file_read_cel_chunk(FILE* f, Sprite* sprite, const LayerList& layers, frame_t frame,
                                    PixelFormat pixelFormat,
                                    FileOp* fop, ASE_Header* header, size_t chunk_end)
{
  /* read chunk data */
  int layer_index = fgetw(f);
  int x = ((short)fgetw(f));
  int y = ((short)fgetw(f));
  int opacity = fgetc(f);
  int cel_type = fgetw(f);
  int z = ((short)fgetw(f));
  Layer* layer;

  ase_file_read_padding(f, 5);

  layer = (layer_index >= 0 && layer_index < int(layers.size()) ? layers[layer_index]: nullptr);
  if (!layer) {
    fop->setError("Frame %d didn't found layer with index %d\n",
                  (int)frame, (int)layer_index);
    return NULL;
  }
  if (layer->isGroup() || layer->cel(frame)) {
    fop->setError("Invalid .ase file (frame %d in layer %d which does not contain images\n",
                  (int)frame, (int)layer_index);
    return NULL;
  }

  // Create the new frame.
  std::shared_ptr<Cel> cel;

  switch (cel_type) {

    case ASE_FILE_RAW_CEL: {
      // Read width and height
      int w = fgetw(f);
      int h = fgetw(f);

      if (w > 0 && h > 0 && w <= kMaxFileImageDimension && h <= kMaxFileImageDimension) {
        ImageRef image(Image::create(pixelFormat, w, h));

        // Read pixel data
        switch (image->pixelFormat()) {

          case IMAGE_RGB:
            read_raw_image<RgbTraits>(f, image.get(), fop, header);
            break;

          case IMAGE_GRAYSCALE:
            read_raw_image<GrayscaleTraits>(f, image.get(), fop, header);
            break;

          case IMAGE_INDEXED:
            read_raw_image<IndexedTraits>(f, image.get(), fop, header);
            break;
        }

        cel = std::make_shared<Cel>(frame, image);
        cel->setPosition(x, y);
        cel->setOpacity(opacity);
      }
      break;
    }

    case ASE_FILE_LINK_CEL: {
      // Read link position
      frame_t link_frame = frame_t(fgetw(f));
      if (auto link = layer->cel(link_frame)) {
        // There were a beta version that allow to the user specify
        // different X, Y, or opacity per link, in that case we must
        // create a copy.
        if (link->x() == x && link->y() == y && link->opacity() == opacity && link->data()->zIndex() == z) {
          cel = Cel::createLink(link);
          cel->setFrame(frame);
        }
        else {
          cel = Cel::createCopy(link);
          cel->setFrame(frame);
          cel->setPosition(x, y);
          cel->setOpacity(opacity);
        }
      } else {
        // Linked cel not found
        return nullptr;
      }
      break;
    }

    case ASE_FILE_COMPRESSED_CEL: {
      // Read width and height
      int w = fgetw(f);
      int h = fgetw(f);

      if (w > 0 && h > 0 && w <= kMaxFileImageDimension && h <= kMaxFileImageDimension) {
        ImageRef image(Image::create(pixelFormat, w, h));

        // Try to read pixel data
        try {
          switch (image->pixelFormat()) {

            case IMAGE_RGB:
              read_compressed_image<RgbTraits>(f, image.get(), chunk_end, fop, header);
              break;

            case IMAGE_GRAYSCALE:
              read_compressed_image<GrayscaleTraits>(f, image.get(), chunk_end, fop, header);
              break;

            case IMAGE_INDEXED:
              read_compressed_image<IndexedTraits>(f, image.get(), chunk_end, fop, header);
              break;
          }
        }
        // OK, in case of error we can show the problem, but continue
        // loading more cels.
        catch (const std::exception& e) {
          fop->setError(e.what());
        }

        cel = std::make_shared<Cel>(frame, image);
        cel->setPosition(x, y);
        cel->setOpacity(opacity);
      }
      break;
    }

    case ASE_FILE_COMPRESSED_TILEMAP: {
      int w = fgetw(f);
      int h = fgetw(f);
      int bits = fgetw(f);
      uint32_t mid = fgetl(f), mx = fgetl(f), my = fgetl(f), md = fgetl(f);
      ase_file_read_padding(f, 10);
      TilesetRef set = sprite->extra()->set(layer->tileset());
      if (!set || w <= 0 || h <= 0 || (bits != 32 && bits != 16 && bits != 8) ||
          w*set->tw > int(kMaxFileImageDimension) || h*set->th > int(kMaxFileImageDimension)) {
        fop->setError("Invalid tilemap in frame %d\n", (int)frame);
        break;
      }
      int bytes = bits/8;
      std::string b = ase_inflate(ase_read_rest(f, chunk_end), size_t(w)*h*bytes);
      auto grid = std::make_shared<TileGrid>();
      grid->w = w;
      grid->h = h;
      grid->pos = gfx::Point(x, y);
      grid->t.resize(size_t(w)*h);
      // Tile 0 wasn't the empty one in old files
      bool old = !(set->flags & 4);
      for (size_t i=0; i<grid->t.size(); ++i) {
        uint32_t v = 0;
        for (int k=0; k<bytes; ++k) v |= uint32_t(uint8_t(b[i*bytes+k])) << (8*k);
        uint32_t id = v & mid;
        if (old) id = (v == (bits == 32 ? 0xffffffffu: (1u << bits)-1) ? 0: id+1);
        if (id >= set->tiles.size()) id = 0;
        grid->t[i] = id | (id && (v & mx) ? kTileFlipX: 0) | (id && (v & my) ? kTileFlipY: 0) | (id && (v & md) ? kTileFlipD: 0);
      }
      ImageRef image = render_tile_grid(*grid, *set, pixelFormat, sprite->transparentColor());
      grid->image = image->id();
      grid->version = image->version();
      cel = std::make_shared<Cel>(frame, image);
      cel->setPosition(x, y);
      cel->setOpacity(opacity);
      cel->data()->setGrid(grid);
      break;
    }

  }

  if (cel)
    cel->data()->setZIndex(z);

  if (cel)
    static_cast<LayerImage*>(layer)->addCel(cel);

  return cel.get();
}

static void ase_file_write_cel_chunk(FILE* f, ASE_FrameHeader* frame_header,
                                     const Cel* cel, const LayerImage* layer, int layer_index, const Sprite* sprite)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_CEL);

  auto link = cel->link();
  TilesetRef set = (layer->isTilemap() ? sprite->extra()->set(layer->tileset()): nullptr);
  TileGridRef grid = cel->data()->grid();
  int cel_type = (link ? ASE_FILE_LINK_CEL:
                  set && grid ? ASE_FILE_COMPRESSED_TILEMAP: ASE_FILE_COMPRESSED_CEL);

  fputw(layer_index, f);
  fputw(cel->x(), f);
  fputw(cel->y(), f);
  fputc(cel->opacity(), f);
  fputw(cel_type, f);
  fputw(cel->data()->zIndex(), f);
  ase_file_write_padding(f, 5);

  switch (cel_type) {

    case ASE_FILE_RAW_CEL: {
      const Image* image = cel->image();

      if (image) {
        // Width and height
        fputw(image->width(), f);
        fputw(image->height(), f);

        // Pixel data
        switch (image->pixelFormat()) {

          case IMAGE_RGB:
            write_raw_image<RgbTraits>(f, image);
            break;

          case IMAGE_GRAYSCALE:
            write_raw_image<GrayscaleTraits>(f, image);
            break;

          case IMAGE_INDEXED:
            write_raw_image<IndexedTraits>(f, image);
            break;
        }
      }
      else {
        // Width and height
        fputw(0, f);
        fputw(0, f);
      }
      break;
    }

    case ASE_FILE_LINK_CEL:
      // Linked cel to another frame
      fputw(link->frame(), f);
      break;

    case ASE_FILE_COMPRESSED_TILEMAP: {
      bool old = !(set->flags & 4);
      fputw(grid->w, f);
      fputw(grid->h, f);
      fputw(32, f);
      fputl(kTileId, f);
      fputl(kTileFlipX, f);
      fputl(kTileFlipY, f);
      fputl(kTileFlipD, f);
      ase_file_write_padding(f, 10);
      std::string b;
      b.reserve(grid->t.size()*4);
      for (uint32_t v : grid->t) {
        if (old) v = (v & kTileId ? v-1: 0xffffffffu);
        for (int k=0; k<4; ++k) b += char(v >> (8*k));
      }
      b = ase_deflate(b);
      fwrite(b.data(), 1, b.size(), f);
      break;
    }

    case ASE_FILE_COMPRESSED_CEL: {
      const Image* image = cel->image();

      if (image) {
        // Width and height
        fputw(image->width(), f);
        fputw(image->height(), f);

        // Pixel data
        switch (image->pixelFormat()) {

          case IMAGE_RGB:
            write_compressed_image<RgbTraits>(f, image);
            break;

          case IMAGE_GRAYSCALE:
            write_compressed_image<GrayscaleTraits>(f, image);
            break;

          case IMAGE_INDEXED:
            write_compressed_image<IndexedTraits>(f, image);
            break;
        }
      }
      else {
        // Width and height
        fputw(0, f);
        fputw(0, f);
      }
      break;
    }
  }
}

static std::shared_ptr<Tileset> ase_file_read_tileset_chunk(FILE* f, Sprite* sprite, long chunk_end, FileOp* fop, ASE_Header* header, bool* shifted)
{
  auto set = std::make_shared<Tileset>();
  set->id = fgetl(f);
  set->flags = fgetl(f);
  int n = fgetl(f);
  set->tw = fgetw(f);
  set->th = fgetw(f);
  set->base = ((short)fgetw(f));
  ase_file_read_padding(f, 14);
  set->name = ase_file_read_string(f);
  if (set->tw < 1 || set->th < 1 || set->tw > 4096 || set->th > 4096 || n < 0 || n > 0xfffff ||
      double(set->tw)*set->th*n > 1 << 28) {
    fop->setError("Invalid tileset\n");
    return nullptr;
  }
  if (set->flags & 1) {
    set->extFile = fgetl(f);
    set->extId = fgetl(f);
  }
  PixelFormat format = sprite->pixelFormat();
  int bpp = (format == IMAGE_RGB ? 4: format == IMAGE_GRAYSCALE ? 2: 1);
  std::string b;
  if (set->flags & 2) {
    fgetl(f);                   // length of the data
    b = ase_inflate(ase_read_rest(f, chunk_end), size_t(set->tw)*set->th*n*bpp);
  }
  else
    b.assign(size_t(set->tw)*set->th*n*bpp, 0);

  *shifted = !(set->flags & 4);
  if (*shifted || !n)
    set->tiles.push_back(empty_tile(*set, format, sprite->transparentColor()));
  size_t o = 0;
  auto next = [&]() -> int { return uint8_t(b[o++]); };
  for (int i=0; i<n; ++i) {
    ImageRef image(Image::create(format, set->tw, set->th));
    image->setMaskColor(sprite->transparentColor());
    for (int y=0; y<set->th; ++y)
      for (int x=0; x<set->tw; ++x) {
        color_t c;
        if (bpp == 4) { int r = next(), g = next(), bl = next(), a = next(); c = rgba(r, g, bl, a); }
        else if (bpp == 2) { int v = next(), a = next(); c = graya(v, a); }
        else c = next();
        put_pixel(image.get(), x, y, c);
      }
    set->tiles.push_back(image);
  }
  return set;
}

static void ase_file_write_tileset_chunk(FILE* f, ASE_FrameHeader* frame_header, const Sprite* sprite, const Tileset* set)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_TILESET);
  size_t first = (set->flags & 4 ? 0: 1);
  fputl(set->id, f);
  fputl(set->flags | 2, f);
  fputl(set->tiles.size()-first, f);
  fputw(set->tw, f);
  fputw(set->th, f);
  fputw(set->base, f);
  ase_file_write_padding(f, 14);
  ase_file_write_string(f, set->name);
  if (set->flags & 1) {
    fputl(set->extFile, f);
    fputl(set->extId, f);
  }
  std::string b;
  for (size_t i=first; i<set->tiles.size(); ++i) {
    const Image* image = set->tiles[i].get();
    for (int y=0; y<set->th; ++y)
      for (int x=0; x<set->tw; ++x) {
        color_t c = get_pixel(image, x, y);
        if (sprite->pixelFormat() == IMAGE_RGB) {
          b += char(rgba_getr(c));
          b += char(rgba_getg(c));
          b += char(rgba_getb(c));
          b += char(rgba_geta(c));
        }
        else if (sprite->pixelFormat() == IMAGE_GRAYSCALE) {
          b += char(graya_getv(c));
          b += char(graya_geta(c));
        }
        else
          b += char(c);
      }
  }
  b = ase_deflate(b);
  fputl(b.size(), f);
  fwrite(b.data(), 1, b.size(), f);
}

static void ase_file_read_slice_chunk(FILE* f, long chunk_end, Slice* slice)
{
  uint32_t n = fgetl(f);
  slice->flags = fgetl(f);
  fgetl(f);
  slice->name = ase_file_read_string(f);
  for (uint32_t i=0; i<n && ftell(f) < chunk_end; ++i) {
    SliceKey k;
    k.frame = fgetl(f);
    k.x = fgetl(f); k.y = fgetl(f); k.w = fgetl(f); k.h = fgetl(f);
    if (slice->flags & 1) { k.cx = fgetl(f); k.cy = fgetl(f); k.cw = fgetl(f); k.ch = fgetl(f); }
    if (slice->flags & 2) { k.px = fgetl(f); k.py = fgetl(f); }
    slice->keys.push_back(k);
  }
}

static void ase_file_write_slice_chunk(FILE* f, ASE_FrameHeader* frame_header, const Slice& slice)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_SLICE);
  fputl(slice.keys.size(), f);
  fputl(slice.flags, f);
  fputl(0, f);
  ase_file_write_string(f, slice.name);
  for (const auto& k : slice.keys) {
    fputl(k.frame, f);
    fputl(k.x, f); fputl(k.y, f); fputl(k.w, f); fputl(k.h, f);
    if (slice.flags & 1) { fputl(k.cx, f); fputl(k.cy, f); fputl(k.cw, f); fputl(k.ch, f); }
    if (slice.flags & 2) { fputl(k.px, f); fputl(k.py, f); }
  }
}

static Mask* ase_file_read_mask_chunk(FILE* f)
{
  int c, u, v, byte;
  Mask* mask;
  // Read chunk data
  int x = fgetw(f);
  int y = fgetw(f);
  int w = fgetw(f);
  int h = fgetw(f);

  ase_file_read_padding(f, 8);
  std::string name = ase_file_read_string(f);

  if (w > kMaxFileImageDimension || h > kMaxFileImageDimension)
    return nullptr;

  mask = new Mask();
  mask->setName(name.c_str());
  mask->replace(gfx::Rect(x, y, w, h));

  // Read image data
  for (v=0; v<h; v++)
    for (u=0; u<(w+7)/8; u++) {
      byte = fgetc(f);
      for (c=0; c<8; c++)
        put_pixel(mask->bitmap(), u*8+c, v, byte & (1<<(7-c)));
    }

  return mask;
}

#if 0
static void ase_file_write_mask_chunk(FILE* f, ASE_FrameHeader* frame_header, Mask* mask)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_MASK);

  int c, u, v, byte;
  const gfx::Rect& bounds(mask->bounds());

  fputw(bounds.x, f);
  fputw(bounds.y, f);
  fputw(bounds.w, f);
  fputw(bounds.h, f);
  ase_file_write_padding(f, 8);

  // Name
  ase_file_write_string(f, mask->name().c_str());

  // Bitmap
  for (v=0; v<bounds.h; v++)
    for (u=0; u<(bounds.w+7)/8; u++) {
      byte = 0;
      for (c=0; c<8; c++)
        if (get_pixel(mask->bitmap(), u*8+c, v))
          byte |= (1<<(7-c));
      fputc(byte, f);
    }
}
#endif

static std::vector<FrameTag*> ase_file_read_frame_tags_chunk(FILE* f, FrameTags* frameTags)
{
  std::vector<FrameTag*> result;
  size_t tags = fgetw(f);

  fgetl(f);                     // 8 reserved bytes
  fgetl(f);

  for (size_t c=0; c<tags; ++c) {
    frame_t from = fgetw(f);
    frame_t to = fgetw(f);
    int aniDir = fgetc(f);
    if (aniDir != int(AniDir::FORWARD) &&
        aniDir != int(AniDir::REVERSE) &&
        aniDir != int(AniDir::PING_PONG) &&
        aniDir != int(AniDir::PING_PONG_REVERSE)) {
      aniDir = int(AniDir::FORWARD);
    }

    int repeat = fgetw(f);
    ase_file_read_padding(f, 6);

    int r = fgetc(f);
    int g = fgetc(f);
    int b = fgetc(f);
    fgetc(f);                     // Skip

    std::string name = ase_file_read_string(f);

    FrameTag* tag = new FrameTag(from, to);
    tag->setColor(doc::rgba(r, g, b, 255));
    tag->setName(name);
    tag->setAniDir((AniDir)aniDir);
    tag->setRepeat(repeat);
    frameTags->add(tag);
    result.push_back(tag);
  }
  return result;
}

static void ase_file_write_frame_tags_chunk(FILE* f, ASE_FrameHeader* frame_header, const FrameTags* frameTags)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_TAGS);

  fputw(frameTags->size(), f);

  fputl(0, f);  // 8 reserved bytes
  fputl(0, f);

  for (const FrameTag* tag : *frameTags) {
    fputw(tag->fromFrame(), f);
    fputw(tag->toFrame(), f);
    fputc((int)tag->aniDir(), f);

    fputw(tag->repeat(), f);
    ase_file_write_padding(f, 6);

    fputc(doc::rgba_getr(tag->color()), f);
    fputc(doc::rgba_getg(tag->color()), f);
    fputc(doc::rgba_getb(tag->color()), f);
    fputc(0, f);

    ase_file_write_string(f, tag->name().c_str());
  }
}

static void ase_file_read_user_data_chunk(FILE* f, UserData* userData, long chunk_end)
{
  size_t flags = fgetl(f);

  if (flags & ASE_USER_DATA_FLAG_HAS_TEXT) {
    std::string text = ase_file_read_string(f);
    userData->setText(text);
  }

  if (flags & ASE_USER_DATA_FLAG_HAS_COLOR) {
    int r = fgetc(f);
    int g = fgetc(f);
    int b = fgetc(f);
    int a = fgetc(f);
    userData->setColor(doc::rgba(r, g, b, a));
  }

  if (flags & ASE_USER_DATA_FLAG_HAS_PROPERTIES)
    userData->setProps(ase_read_rest(f, chunk_end));
}

static void ase_file_write_user_data_chunk(FILE* f, ASE_FrameHeader* frame_header, const UserData* userData)
{
  ChunkWriter chunk(f, frame_header, ASE_FILE_CHUNK_USER_DATA);

  int flags = 0;
  if (!userData->text().empty())
    flags |= ASE_USER_DATA_FLAG_HAS_TEXT;
  if (doc::rgba_geta(userData->color()))
    flags |= ASE_USER_DATA_FLAG_HAS_COLOR;
  if (!userData->props().empty())
    flags |= ASE_USER_DATA_FLAG_HAS_PROPERTIES;
  fputl(flags, f);

  if (flags & ASE_USER_DATA_FLAG_HAS_TEXT)
    ase_file_write_string(f, userData->text().c_str());

  if (flags & ASE_USER_DATA_FLAG_HAS_COLOR) {
    fputc(doc::rgba_getr(userData->color()), f);
    fputc(doc::rgba_getg(userData->color()), f);
    fputc(doc::rgba_getb(userData->color()), f);
    fputc(doc::rgba_geta(userData->color()), f);
  }

  if (flags & ASE_USER_DATA_FLAG_HAS_PROPERTIES)
    fwrite(userData->props().data(), 1, userData->props().size(), f);
}

} // namespace app
