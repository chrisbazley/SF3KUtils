/*
 * SFToSpr test: graphics conversion routines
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
  BufferSize = 90000,
  NumPlanets = 2,
  RenderOffset = 73,
  StarsHeight = -41,
  PaintX0 = -12,
  PaintY0 = -31,
  PaintX1 = -27,
  PaintY1 = -6,
};

static char const SkyCSV[] = "73,-41\n",
                  TilesCSV[] = "0,1,2,1\n2,1,0,2\n3,9,27,81\n",
                  PlanetsCSV[] = "-12,-31\n-27,-6\n";

static long int make_sky(void *const buffer, size_t const size)
{
  Writer writer;
  assert(writer_mem_init(&writer, buffer, size));
  assert(writer_fwrite_int32(RenderOffset, &writer));
  assert(writer_fwrite_int32(StarsHeight, &writer));
  for (int y = 0; y < SkyHeight; ++y)
  {
    for (int x = 0; x < WORD_ALIGN(SkyWidth); ++x)
    {
      assert(writer_fputc(conv_test_pixel(0, x, y), &writer) != EOF);
    }
  }
  return finish_writer(&writer);
}

static long int make_planets(void *const buffer, size_t const size)
{
  static PlanetsPaintOffset const coords[NumPlanets] = {
    {PaintX0, PaintY0}, {PaintX1, PaintY1}
  };
  int32_t const header_size = sizeof(int32_t) * 9;

  Writer writer;
  assert(writer_mem_init(&writer, buffer, size));
  assert(writer_fwrite_int32(NumPlanets - 1, &writer));
  for (int planet = 0; planet < NumPlanets; ++planet)
  {
    assert(writer_fwrite_int32(coords[planet].x_offset, &writer));
    assert(writer_fwrite_int32(coords[planet].y_offset, &writer));
  }
  for (int planet = 0; planet < NumPlanets; ++planet)
  {
    int32_t const image_a = header_size +
      (planet * 2 * PlanetBitmapSize);
    assert(writer_fwrite_int32(image_a, &writer));
    assert(writer_fwrite_int32(image_a + PlanetBitmapSize, &writer));
  }

  for (int planet = 0; planet < NumPlanets; ++planet)
  {
    for (int image = 0; image < 2; ++image)
    {
      for (int y = 0; y < PlanetHeight; ++y)
      {
        for (int x = 0; x < WORD_ALIGN(PlanetWidth); ++x)
        {
          bool const margin = image == 0 ? x >= PlanetSprWidth :
                                           x < PlanetMargin;
          uint8_t value = 0;
          if (!margin)
          {
            int const sprite_x = image == 0 ? x : x - PlanetMargin;
            value = conv_test_pixel(planet, sprite_x, y);
          }
          assert(writer_fputc(value, &writer) != EOF);
        }
      }
    }
  }
  return finish_writer(&writer);
}

static SFError from_sky(Reader *const reader, Writer *const writer,
                        ScanSpritesContext const *const context)
{
  return sprites_to_sky(reader, writer, &context->sky);
}

static SFError from_planets(Reader *const reader, Writer *const writer,
                            ScanSpritesContext const *const context)
{
  return sprites_to_planets(reader, writer, &context->planets);
}

static void prepare_sky_context(ScanSpritesContext *const context)
{
  assert(!context->sky.got_hdr);
  context->sky.hdr.render_offset = RenderOffset;
  context->sky.hdr.min_stars_height = StarsHeight;
}

static void prepare_planets_context(ScanSpritesContext *const context)
{
  assert(!context->planets.got_hdr);
  context->planets.hdr.paint_coords[0] =
    (PlanetsPaintOffset){PaintX0, PaintY0};
  context->planets.hdr.paint_coords[1] =
    (PlanetsPaintOffset){PaintX1, PaintY1};
}

static void test_sizes(void)
{
  MapTilesHeader tiles = {.last_tile_num = NumTiles - 1};
  PlanetsHeader planets = {.last_image_num = NumPlanets - 1};
  assert(tiles_size(&tiles) == 16 + NumTiles * MapTileBitmapSize);
  assert(planets_size(&planets) == 36 + NumPlanets * 2 * PlanetBitmapSize);
  assert(sky_size() == 8 + SkyBitmapSize);
}

static void test_sky_round_trip(void)
{
  uint8_t source[BufferSize], sprites[BufferSize], result[BufferSize];
  long int const source_size = make_sky(source, sizeof(source));
  ScanSpritesContext context;
  check_round_trip(source, (size_t)source_size, sky_to_sprites_ext,
                   from_sky, NULL, &context, sprites, sizeof(sprites),
                   result, sizeof(result));
  assert(context.sky.count == 1);
  assert(context.sky.got_hdr);
  assert(context.sky.hdr.render_offset == RenderOffset);
  assert(context.sky.hdr.min_stars_height == StarsHeight);
  assert(count_spr_types(&context) == 1);
}

static void test_planets_round_trip(void)
{
  uint8_t source[BufferSize], sprites[BufferSize], result[BufferSize];
  long int const source_size = make_planets(source, sizeof(source));
  ScanSpritesContext context;
  check_round_trip(source, (size_t)source_size, planets_to_sprites_ext,
                   from_planets, NULL, &context, sprites, sizeof(sprites),
                   result, sizeof(result));
  assert(context.planets.count == NumPlanets);
  assert(context.planets.got_hdr);
  assert(context.planets.hdr.last_image_num == NumPlanets - 1);
  assert(count_spr_types(&context) == 1);
}

static void test_sky_nonextended_round_trip(void)
{
  uint8_t sky_data[BufferSize], sprites[BufferSize], result[BufferSize];
  ScanSpritesContext context;
  long int const data_size = make_sky(sky_data, sizeof(sky_data));
  check_round_trip(sky_data, (size_t)data_size, sky_to_sprites,
                   from_sky, prepare_sky_context, &context,
                   sprites, sizeof(sprites), result, sizeof(result));
}

static void test_planets_nonextended_round_trip(void)
{
  uint8_t planets_data[BufferSize], sprites[BufferSize], result[BufferSize];
  ScanSpritesContext context;
  long int const data_size = make_planets(planets_data,
                                           sizeof(planets_data));
  check_round_trip(planets_data, (size_t)data_size,
                   planets_to_sprites, from_planets, prepare_planets_context, &context,
                   sprites, sizeof(sprites), result, sizeof(result));
}

static void test_sky_to_csv(void)
{
  uint8_t sky_data[BufferSize], csv[256];
  Reader reader;
  Writer writer;

  long int const len = make_sky(sky_data, sizeof(sky_data));
  assert(reader_mem_init(&reader, sky_data, (size_t)len));
  assert(writer_mem_init(&writer, csv, sizeof(csv)));
  assert(sky_to_csv(&reader, &writer) == SFError_OK);
  long int const csv_len = finish_writer(&writer);
  assert((size_t)csv_len == strlen(SkyCSV));
  assert(memcmp(csv, SkyCSV, (size_t)csv_len) == 0);
  reader_destroy(&reader);
}

static void test_tiles_to_csv(void)
{
  uint8_t tiles_data[BufferSize], csv[256];
  Reader reader;
  Writer writer;

  long int const len = make_tiles(tiles_data, sizeof(tiles_data));
  assert(reader_mem_init(&reader, tiles_data, (size_t)len));
  assert(writer_mem_init(&writer, csv, sizeof(csv)));
  assert(tiles_to_csv(&reader, &writer) == SFError_OK);
  long int const csv_len = finish_writer(&writer);
  assert((size_t)csv_len == strlen(TilesCSV));
  assert(memcmp(csv, TilesCSV, (size_t)csv_len) == 0);
  reader_destroy(&reader);
}

static void test_planets_to_csv(void)
{
  uint8_t planets_data[BufferSize], csv[256];
  Reader reader;
  Writer writer;

  long int const len = make_planets(planets_data, sizeof(planets_data));
  assert(reader_mem_init(&reader, planets_data, (size_t)len));
  assert(writer_mem_init(&writer, csv, sizeof(csv)));
  assert(planets_to_csv(&reader, &writer) == SFError_OK);
  long int const csv_len = finish_writer(&writer);
  assert((size_t)csv_len == strlen(PlanetsCSV));
  assert(memcmp(csv, PlanetsCSV, (size_t)csv_len) == 0);
  reader_destroy(&reader);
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

static SFError unexpected_conversion(ConvertIter *const iter)
{
  (void)iter;
  assert(!"A completed iterator must not convert another item");
  return SFError_Done;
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

static void check_to_sprites_error(void const *const data, size_t const size,
                                   ToSpritesFn *const convert,
                                   SFError const expected)
{
  uint8_t sprites[BufferSize];
  Reader reader;
  Writer writer;
  assert(reader_mem_init(&reader, data, size));
  assert(writer_mem_init(&writer, sprites, sizeof(sprites)));
  assert(convert(&reader, &writer) == expected);
  finish_writer(&writer);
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

static void test_unknown_sprite_extension(void)
{
  uint8_t extension[32], area[64];
  Writer writer;
  assert(writer_mem_init(&writer, extension, sizeof(extension)));
  assert(writer_fwrite("????", 4, 1, &writer) == 1);
  long int extension_size = finish_writer(&writer);
  long int area_size = make_sprite_area(area, sizeof(area), 0,
                                        16 + (int32_t)extension_size, 16 + (int32_t)extension_size,
                                        extension, (size_t)extension_size);
  check_scan_error(area, (size_t)area_size, SFError_OK);
}

static void test_repair_sky_extension(void)
{
  uint8_t extension[32], area[64];
  Writer writer;
  assert(writer_mem_init(&writer, extension, sizeof(extension)));
  assert(writer_fwrite("HEIG", 4, 1, &writer) == 1);
  assert(writer_fwrite_int32(-1, &writer));
  assert(writer_fwrite_int32(2049, &writer));
  long int const extension_size = finish_writer(&writer);
  long int const area_size = make_sprite_area(area, sizeof(area), 0,
                                              16 + (int32_t)extension_size, 16 + (int32_t)extension_size,
                                              extension, (size_t)extension_size);
  Reader reader;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, area, (size_t)area_size));
  assert(scan_sprite_file(&reader, &context) == SFError_OK);
  assert(context.sky.got_hdr);
  assert(context.sky.fixed_render);
  assert(context.sky.fixed_stars);
  assert(context.sky.hdr.render_offset == 0);
  assert(context.sky.hdr.min_stars_height == 2048);
  reader_destroy(&reader);
}

static void test_negative_planet_extension_count(void)
{
  uint8_t extension[32], area[64];
  Writer writer;
  assert(writer_mem_init(&writer, extension, sizeof(extension)));
  assert(writer_fwrite("OFFS", 4, 1, &writer) == 1);
  assert(writer_fwrite_int32(-1, &writer));
  long int const extension_size = finish_writer(&writer);
  long int const area_size = make_sprite_area(area, sizeof(area), 0,
                                              16 + (int32_t)extension_size, 16 + (int32_t)extension_size,
                                              extension, (size_t)extension_size);
  check_scan_error(area, (size_t)area_size, SFError_BadNumGFX);
}

#ifdef FORTIFY
static void check_to_sprites_alloc_failure(ToSpritesFn *const convert)
{
  uint8_t input[1] = {0}, output[1];
  Reader reader;
  Writer writer;
  assert(reader_mem_init(&reader, input, sizeof input));
  assert(writer_mem_init(&writer, output, sizeof output));
  Fortify_SetFailRate(100);
  assert(convert(&reader, &writer) == SFError_NoMem);
  Fortify_SetFailRate(0);
  assert(finish_writer(&writer) == 0);
  reader_destroy(&reader);
}

static void check_from_sprites_alloc_failure(FromSpritesFn *const convert)
{
  uint8_t input[1] = {0}, output[1];
  Reader reader;
  Writer writer;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof context);
  assert(reader_mem_init(&reader, input, sizeof input));
  assert(writer_mem_init(&writer, output, sizeof output));
  Fortify_SetFailRate(100);
  assert(convert(&reader, &writer, &context) == SFError_NoMem);
  Fortify_SetFailRate(0);
  assert(finish_writer(&writer) == 0);
  reader_destroy(&reader);
}

static void test_scan_alloc_failure(void)
{
  uint8_t input[1] = {0};
  Reader reader;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof context);
  assert(reader_mem_init(&reader, input, sizeof input));
  Fortify_SetFailRate(100);
  assert(scan_sprite_file(&reader, &context) == SFError_NoMem);
  Fortify_SetFailRate(0);
  reader_destroy(&reader);
}

static void test_tiles_to_sprites_alloc_failure(void)
{
  check_to_sprites_alloc_failure(tiles_to_sprites);
}

static void test_tiles_to_sprites_ext_alloc_failure(void)
{
  check_to_sprites_alloc_failure(tiles_to_sprites_ext);
}

static void test_planets_to_sprites_alloc_failure(void)
{
  check_to_sprites_alloc_failure(planets_to_sprites);
}

static void test_planets_to_sprites_ext_alloc_failure(void)
{
  check_to_sprites_alloc_failure(planets_to_sprites_ext);
}

static void test_sky_to_sprites_alloc_failure(void)
{
  check_to_sprites_alloc_failure(sky_to_sprites);
}

static void test_sky_to_sprites_ext_alloc_failure(void)
{
  check_to_sprites_alloc_failure(sky_to_sprites_ext);
}

static void test_sprites_to_tiles_alloc_failure(void)
{
  check_from_sprites_alloc_failure(from_tiles);
}

static void test_sprites_to_planets_alloc_failure(void)
{
  check_from_sprites_alloc_failure(from_planets);
}

static void test_sprites_to_sky_alloc_failure(void)
{
  check_from_sprites_alloc_failure(from_sky);
}
#endif

void Conv_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "File sizes", test_sizes },
    { "Sky extended sprite round trip", test_sky_round_trip },
    { "Planet extended sprite round trip", test_planets_round_trip },
    { "Sky non-extended sprite round trip", test_sky_nonextended_round_trip },
    { "Planet non-extended sprite round trip",
      test_planets_nonextended_round_trip },
    { "Convert sky to CSV", test_sky_to_csv },
    { "Convert map tiles to CSV", test_tiles_to_csv },
    { "Convert planets to CSV", test_planets_to_csv },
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
    { "Ignore an unknown sprite extension", test_unknown_sprite_extension },
    { "Repair a sky sprite extension", test_repair_sky_extension },
    { "Reject a negative planet extension count",
      test_negative_planet_extension_count },
#ifdef FORTIFY
    { "Fail to allocate a sprite scanner", test_scan_alloc_failure },
    { "Fail to allocate a map tile-to-sprite converter",
      test_tiles_to_sprites_alloc_failure },
    { "Fail to allocate an extended map tile-to-sprite converter",
      test_tiles_to_sprites_ext_alloc_failure },
    { "Fail to allocate a planet-to-sprite converter",
      test_planets_to_sprites_alloc_failure },
    { "Fail to allocate an extended planet-to-sprite converter",
      test_planets_to_sprites_ext_alloc_failure },
    { "Fail to allocate a sky-to-sprite converter",
      test_sky_to_sprites_alloc_failure },
    { "Fail to allocate an extended sky-to-sprite converter",
      test_sky_to_sprites_ext_alloc_failure },
    { "Fail to allocate a sprite-to-map tile converter",
      test_sprites_to_tiles_alloc_failure },
    { "Fail to allocate a sprite-to-planet converter",
      test_sprites_to_planets_alloc_failure },
    { "Fail to allocate a sprite-to-sky converter",
      test_sprites_to_sky_alloc_failure },
#endif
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
