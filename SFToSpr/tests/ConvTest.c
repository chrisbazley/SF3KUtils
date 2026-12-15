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

enum { BufferSize = 90000 };

static char const SkyCSV[] = "73,-41\n",
                  TilesCSV[] = "0,1,2,1\n2,1,0,2\n3,9,27,81\n",
                  PlanetsCSV[] = "-12,-31\n-27,-6\n";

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
    { "Convert sky to CSV", test_sky_to_csv },
    { "Convert map tiles to CSV", test_tiles_to_csv },
    { "Convert planets to CSV", test_planets_to_csv },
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
