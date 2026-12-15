/*
 * SFToSpr test: conversion bounds and error checks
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

enum { NumPlanets = PlanetMax + 1 };

static SFError unexpected_conversion(ConvertIter *const iter)
{
  (void)iter;
  assert(!"A completed iterator must not convert another item");
  return SFError_Done;
}

static void check_to_sprites_error(void const *const data, size_t const size,
                                   ToSpritesFn *const convert,
                                   SFError const expected)
{
  /* Invalid headers must be rejected before any sprite is written. */
  uint8_t sprites[32];
  Reader reader;
  Writer writer;
  assert(reader_mem_init(&reader, data, size));
  assert(writer_mem_init(&writer, sprites, sizeof(sprites)));
  assert(convert(&reader, &writer) == expected);
  finish_writer(&writer);
  reader_destroy(&reader);
}

static void test_sizes(void)
{
  MapTilesHeader tiles = {.last_tile_num = NumTiles - 1};
  PlanetsHeader planets = {.last_image_num = NumPlanets - 1};
  assert(tiles_size(&tiles) == 16 + NumTiles * MapTileBitmapSize);
  assert(planets_size(&planets) == 36 + NumPlanets * 2 * PlanetBitmapSize);
  assert(sky_size() == 8 + SkyBitmapSize);
}

static void test_convert_truncated_sky(void)
{
  uint8_t sky_data[1] = {0};
  uint8_t sprite_data[32];
  Reader reader;
  Writer writer;

  assert(reader_mem_init(&reader, sky_data, 0));
  assert(writer_mem_init(&writer, sprite_data, sizeof(sprite_data)));
  assert(sky_to_sprites(&reader, &writer) == SFError_Trunc);
  assert(finish_writer(&writer) == 0);
  reader_destroy(&reader);
}

static void test_convert_advance_done(void)
{
  Reader reader;
  assert(reader_mem_init(&reader, "", 0));
  ConvertIter iter = {.pos = 0, .count = 0, .reader = &reader,
                      .writer = NULL, .convert = unexpected_conversion};
  assert(convert_advance(&iter) == SFError_Done);
  assert(convert_finish(&iter) == SFError_OK);
  reader_destroy(&reader);
}

static void test_negative_tile_count(void)
{
  uint8_t data[64];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(-1, &writer));
  long int size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, tiles_to_sprites,
                         SFError_BadNumGFX);
}

static void test_excessive_tile_count(void)
{
  uint8_t data[64];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(MapTileMax + 1, &writer));
  long int const size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, tiles_to_sprites,
                         SFError_BadNumGFX);
}

static void test_bad_tile_animation(void)
{
  uint8_t data[64];
  Writer writer;
  uint8_t const bad_animation[MapAnimFrameCount] = {0, 1, 3, 0},
                good_animation[MapAnimFrameCount] = {0, 1, 2, 0},
                triggers[MapAnimTriggerCount] = {0};
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(2, &writer));
  assert(writer_fwrite(bad_animation, sizeof(bad_animation), 1, &writer) == 1);
  assert(writer_fwrite(good_animation, sizeof(good_animation), 1, &writer) == 1);
  assert(writer_fwrite(triggers, sizeof(triggers), 1, &writer) == 1);
  long int const size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, tiles_to_sprites,
                         SFError_BadAnims);
}

static void test_bad_sky_render_offset(void)
{
  uint8_t data[16];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(-1, &writer));
  assert(writer_fwrite_int32(0, &writer));
  long int size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, sky_to_sprites, SFError_BadRend);
}

static void test_bad_sky_stars_height(void)
{
  uint8_t data[16];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(2049, &writer));
  long int const size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, sky_to_sprites, SFError_BadStar);
}

static void test_truncated_sky_header(void)
{
  uint8_t data[16];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(0, &writer));
  long int const size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, sky_to_sprites, SFError_Trunc);
}

static void test_excessive_planet_count(void)
{
  uint8_t data[128];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(PlanetMax + 1, &writer));
  long int size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, planets_to_sprites,
                         SFError_BadNumGFX);
}

static void test_bad_planet_paint_offset(void)
{
  uint8_t data[128];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(1, &writer));
  assert(writer_fwrite_int32(0, &writer));
  long int const size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, planets_to_sprites,
                         SFError_BadPaintOff);
}

static void test_bad_planet_data_offset(void)
{
  uint8_t data[128];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(35, &writer));
  assert(writer_fwrite_int32(35 + PlanetBitmapSize, &writer));
  long int const size = finish_writer(&writer);
  check_to_sprites_error(data, (size_t)size, planets_to_sprites,
                         SFError_BadDataOff);
}

void ConvChecks_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "File sizes", test_sizes },
    { "Convert truncated sky", test_convert_truncated_sky },
    { "Advance an already-complete iterator", test_convert_advance_done },
    { "Reject a negative map tile count", test_negative_tile_count },
    { "Reject an excessive map tile count", test_excessive_tile_count },
    { "Reject a bad map tile animation", test_bad_tile_animation },
    { "Reject a bad sky render offset", test_bad_sky_render_offset },
    { "Reject a bad sky stars height", test_bad_sky_stars_height },
    { "Reject a truncated sky header", test_truncated_sky_header },
    { "Reject an excessive planet count", test_excessive_planet_count },
    { "Reject a bad planet paint offset", test_bad_planet_paint_offset },
    { "Reject a bad planet data offset", test_bad_planet_data_offset },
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
