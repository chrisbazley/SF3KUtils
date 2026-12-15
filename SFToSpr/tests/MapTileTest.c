/*
 * SFToSpr test: map tile conversion
 * Copyright (C) 2026 Christopher Bazley
 */

#undef NDEBUG

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "Macros.h"
#include "Debug.h"
#include "ReaderMem.h"
#include "WriterMem.h"

#include "Tests.h"
#include "ConvTestUtil.h"
#include "../SFgfxconv.h"

#ifdef USE_OPTIONAL
#include "Optional.h"
#endif

enum
{
  TileHeaderSize = sizeof(int32_t) + 2 * MapAnimFrameCount + MapAnimTriggerCount,
  TileFileSize = TileHeaderSize + NumTiles * MapTileBitmapSize,
  /* The sprite file omits the in-memory area's size word. */
  SpriteFileSize = 3 * sizeof(int32_t) +
                   NumTiles * (11 * sizeof(int32_t) + MapTileBitmapSize),
  ExtendedSpriteFileSize = SpriteFileSize + 4 + 2 * MapAnimFrameCount +
                           MapAnimTriggerCount,
};

/* The cases run one at a time. Share their buffers to keep them off the stack. */
static uint8_t tiles_data[TileFileSize], result[TileFileSize];
static uint8_t expected_sprites[ExtendedSpriteFileSize], actual_sprites[ExtendedSpriteFileSize];

static uint8_t const splash_anim_1[MapAnimFrameCount] = {0, 1, 2, 1},
                     splash_anim_2[MapAnimFrameCount] = {2, 1, 0, 2},
                     splash_2_triggers[MapAnimTriggerCount] = {3, 9, 27, 81};

long int make_tiles(void *const buffer, size_t const size)
{
  Writer writer;
  assert(writer_mem_init(&writer, buffer, size));
  assert(writer_fwrite_int32(NumTiles - 1, &writer));
  assert(writer_fwrite(splash_anim_1, sizeof(splash_anim_1), 1, &writer) == 1);
  assert(writer_fwrite(splash_anim_2, sizeof(splash_anim_2), 1, &writer) == 1);
  assert(writer_fwrite(splash_2_triggers, sizeof(splash_2_triggers), 1, &writer) == 1);
  for (int tile = 0; tile < NumTiles; ++tile)
  {
    for (int y = 0; y < MapTileHeight; ++y)
    {
      for (int x = 0; x < WORD_ALIGN(MapTileWidth); ++x)
      {
        assert(writer_fputc(conv_test_pixel(tile, x, y), &writer) != EOF);
      }
    }
  }
  return finish_writer(&writer);
}

SFError from_tiles(Reader *const reader, Writer *const writer,
                          ScanSpritesContext const *const context)
{
  return sprites_to_tiles(reader, writer, &context->tiles);
}

static void prepare_tiles_context(ScanSpritesContext *const context)
{
  assert(!context->tiles.got_hdr);
  for (size_t i = 0; i < MapAnimFrameCount; ++i)
  {
    context->tiles.hdr.splash_anim_1[i] = splash_anim_1[i];
    context->tiles.hdr.splash_anim_2[i] = splash_anim_2[i];
  }
  for (int i = 0; i < MapAnimTriggerCount; ++i)
  {
    context->tiles.hdr.splash_2_triggers[i] = splash_2_triggers[i];
  }
}

static void test_tiles_round_trip(void)
{
  /* Check that the sprite extension preserves the tile header and pixels. */
  long int const source_size = make_tiles(tiles_data, sizeof(tiles_data));
  ScanSpritesContext context;
  check_round_trip(tiles_data, (size_t)source_size, tiles_to_sprites_ext,
                   from_tiles, NULL, &context, actual_sprites, sizeof(actual_sprites),
                   result, sizeof(result));
  assert(context.tiles.count == NumTiles);
  assert(context.tiles.got_hdr);
  assert(context.tiles.hdr.last_tile_num == NumTiles - 1);
  assert(count_spr_types(&context) == 1);
}

static void test_tiles_nonextended_round_trip(void)
{
  /* Supply the missing animation header and verify the reconstructed file. */
  ScanSpritesContext context;
  long int const data_size = make_tiles(tiles_data, sizeof(tiles_data));
  check_round_trip(tiles_data, (size_t)data_size,
                   tiles_to_sprites, from_tiles, prepare_tiles_context, &context,
                   actual_sprites, SpriteFileSize, result, sizeof(result));
}

static void test_incremental_conversion(void)
{
  /* Compare stepped conversion with the one-shot sprite file and original tiles. */
  long int const tiles_data_size = make_tiles(tiles_data, sizeof(tiles_data));
  Reader reader;
  Writer writer;
  TilesToSpritesIter to_sprites_iter;
  ScanSpritesIter scan_iter;
  SpritesToTilesIter from_sprites_iter;
  ScanSpritesContext context;

  assert(reader_mem_init(&reader, tiles_data, (size_t)tiles_data_size));
  assert(writer_mem_init(&writer, expected_sprites, sizeof(expected_sprites)));
  assert(tiles_to_sprites_ext(&reader, &writer) == SFError_OK);
  long int const expected_size = finish_writer(&writer);
  reader_destroy(&reader);

  assert(reader_mem_init(&reader, tiles_data, (size_t)tiles_data_size));
  assert(writer_mem_init(&writer, actual_sprites, sizeof(actual_sprites)));
  assert(tiles_to_sprites_ext_init(&to_sprites_iter, &reader, &writer) ==
         SFError_OK);
  assert(to_sprites_iter.super.pos == 0);
  assert(to_sprites_iter.super.count == NumTiles);
  assert(convert_advance(&to_sprites_iter.super) == SFError_OK);
  assert(to_sprites_iter.super.pos == 1);
  assert(convert_finish(&to_sprites_iter.super) == SFError_OK);
  assert(to_sprites_iter.super.pos == NumTiles);
  long int const actual_size = finish_writer(&writer);
  reader_destroy(&reader);
  check_bytes(expected_sprites, (size_t)expected_size,
              actual_sprites, (size_t)actual_size);

  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, actual_sprites, (size_t)actual_size));
  assert(scan_sprite_file_init(&scan_iter, &reader, &context) == SFError_OK);
  assert(scan_iter.super.pos == 0);
  assert(scan_iter.super.count == NumTiles);
  assert(convert_advance(&scan_iter.super) == SFError_OK);
  assert(scan_iter.super.pos == 1);
  assert(convert_finish(&scan_iter.super) == SFError_OK);
  assert(scan_iter.super.pos == NumTiles);
  assert(context.tiles.count == NumTiles);
  assert(context.tiles.got_hdr);
  reader_destroy(&reader);

  assert(reader_mem_init(&reader, actual_sprites, (size_t)actual_size));
  assert(writer_mem_init(&writer, result, sizeof(result)));
  assert(sprites_to_tiles_init(&from_sprites_iter, &reader, &writer,
                               &context.tiles) == SFError_OK);
  assert(from_sprites_iter.super.pos == 0);
  assert(from_sprites_iter.super.count == NumTiles);
  assert(convert_advance(&from_sprites_iter.super) == SFError_OK);
  assert(from_sprites_iter.super.pos == 1);
  assert(convert_finish(&from_sprites_iter.super) == SFError_OK);
  assert(from_sprites_iter.super.pos == NumTiles);
  long int const result_size = finish_writer(&writer);
  reader_destroy(&reader);
  check_bytes(tiles_data, (size_t)tiles_data_size,
              result, (size_t)result_size);
}

static void test_sparse_tiles(void)
{
  /* Check that a missing tile is written as black. */
  long int const sprites_size = make_one_tile_sprite(
                                                     actual_sprites, MapTileBitmapSize + 64, "tile_1", 13, MapTileWidth / 4 - 1,
                                                     MapTileHeight - 1, 0, 31);
  Reader reader;
  Writer writer;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, actual_sprites, (size_t)sprites_size));
  assert(scan_sprite_file(&reader, &context) == SFError_OK);
  reader_destroy(&reader);
  assert(context.tiles.count == 1);
  assert(context.tiles.hdr.last_tile_num == 1);

  assert(reader_mem_init(&reader, actual_sprites, (size_t)sprites_size));
  assert(writer_mem_init(&writer, result, TileHeaderSize + 2 * MapTileBitmapSize));
  assert(sprites_to_tiles(&reader, &writer, &context.tiles) == SFError_OK);
  long int const tiles_size = finish_writer(&writer);
  reader_destroy(&reader);
  assert(tiles_size == 16 + 2 * MapTileBitmapSize);

  Reader tiles_reader;
  assert(reader_mem_init(&tiles_reader, result, (size_t)tiles_size));
  assert(reader_fseek(&tiles_reader, 16, SEEK_SET) == 0);
  for (int i = 0; i < MapTileBitmapSize; ++i)
  {
    assert(reader_fgetc(&tiles_reader) == 0);
  }
  reader_destroy(&tiles_reader);
}

void MapTile_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "Map tile extended sprite round trip", test_tiles_round_trip },
    { "Map tile non-extended sprite round trip",
      test_tiles_nonextended_round_trip },
    { "Incremental map tile conversion", test_incremental_conversion },
    { "Reconstruct a missing tile as black", test_sparse_tiles },
  };

  for (size_t count = 0; count < ARRAY_SIZE(unit_tests); ++count)
  {
    DEBUGF("Test %zu/%zu : %s\n", 1 + count, ARRAY_SIZE(unit_tests),
           unit_tests[count].test_name);
    Fortify_EnterScope();
    unit_tests[count].test_func();
    Fortify_LeaveScope();
  }
}
