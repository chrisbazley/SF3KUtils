/*
 * SFToSpr test: CSV import
 * Copyright (C) 2026 Christopher Bazley
 */

#undef NDEBUG

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "Macros.h"
#include "Debug.h"
#include "ReaderMem.h"

#include "Tests.h"
#include "../SFgfxconv.h"

#ifdef USE_OPTIONAL
#include "Optional.h"
#endif

enum
{
  NumTiles = 3,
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

static void check_csv_result(char const *const csv, SFError const expected,
                             SFError (*const convert)(Reader *, void *),
                             void *const header)
{
  Reader reader;
  assert(reader_mem_init(&reader, csv, strlen(csv)));
  assert(convert(&reader, header) == expected);
  reader_destroy(&reader);
}

static SFError csv_to_tiles_adapter(Reader *const reader, void *const header)
{
  return csv_to_tiles(reader, header);
}

static SFError csv_to_planets_adapter(Reader *const reader, void *const header)
{
  return csv_to_planets(reader, header);
}

static SFError csv_to_sky_adapter(Reader *const reader, void *const header)
{
  return csv_to_sky(reader, header);
}

static void test_csv_to_sky(void)
{
  Reader reader;
  SkyHeader sky = {0};
  assert(reader_mem_init(&reader, SkyCSV, strlen(SkyCSV)));
  assert(csv_to_sky(&reader, &sky) == SFError_OK);
  assert(sky.render_offset == RenderOffset);
  assert(sky.min_stars_height == StarsHeight);
  reader_destroy(&reader);
}

static void test_csv_to_tiles(void)
{
  Reader reader;
  MapTilesHeader tiles = {.last_tile_num = NumTiles - 1};
  assert(reader_mem_init(&reader, TilesCSV, strlen(TilesCSV)));
  assert(csv_to_tiles(&reader, &tiles) == SFError_OK);
  assert(tiles.splash_anim_1[2] == 2);
  assert(tiles.splash_anim_2[0] == 2);
  assert(tiles.splash_2_triggers[3] == 81);
  reader_destroy(&reader);
}

static void test_csv_to_planets(void)
{
  Reader reader;
  PlanetsHeader planets = {.last_image_num = NumPlanets - 1};
  assert(reader_mem_init(&reader, PlanetsCSV, strlen(PlanetsCSV)));
  assert(csv_to_planets(&reader, &planets) == SFError_OK);
  assert(planets.paint_coords[0].x_offset == PaintX0);
  assert(planets.paint_coords[0].y_offset == PaintY0);
  assert(planets.paint_coords[1].x_offset == PaintX1);
  assert(planets.paint_coords[1].y_offset == PaintY1);
  reader_destroy(&reader);
}

static void test_tiles_csv_repairs(void)
{
  MapTilesHeader tiles = {.last_tile_num = NumTiles - 1};
  check_csv_result("-1,3,1,2\n9,-2,1,0\n-1,256,2,3\n",
                   SFError_ForceAnim, csv_to_tiles_adapter, &tiles);
  assert(tiles.splash_anim_1[0] == 0);
  assert(tiles.splash_anim_1[1] == NumTiles - 1);
  assert(tiles.splash_anim_2[0] == NumTiles - 1);
  assert(tiles.splash_anim_2[1] == 0);
  assert(tiles.splash_2_triggers[0] == 0);
  assert(tiles.splash_2_triggers[1] == UINT8_MAX);
}

static void test_planets_csv_repairs(void)
{
  PlanetsHeader planets = {.last_image_num = 1};
  check_csv_result("1,-37\n-37,1\n", SFError_ForceOff,
                   csv_to_planets_adapter, &planets);
  assert(planets.paint_coords[0].x_offset == 0);
  assert(planets.paint_coords[0].y_offset == -PlanetHeight);
  assert(planets.paint_coords[1].x_offset == -PlanetWidth);
  assert(planets.paint_coords[1].y_offset == 0);
}

static void test_sky_csv_repairs(void)
{
  SkyHeader sky = {0};
  check_csv_result("-1,2049\n", SFError_ForceSky,
                   csv_to_sky_adapter, &sky);
  assert(sky.render_offset == 0);
  assert(sky.min_stars_height == 2048);
  check_csv_result("2049,-32769\n", SFError_ForceSky,
                   csv_to_sky_adapter, &sky);
  assert(sky.render_offset == 2048);
  assert(sky.min_stars_height == -32768);
}

static void test_tiles_csv_overflow(void)
{
  char csv[256];
  memset(csv, '0', sizeof(csv));
  MapTilesHeader tiles = {.last_tile_num = 0};
  Reader reader;

  assert(reader_mem_init(&reader, csv, sizeof(csv)));
  assert(csv_to_tiles(&reader, &tiles) == SFError_StrOFlo);
  reader_destroy(&reader);
}

static void test_planets_csv_overflow(void)
{
  char csv[256];
  memset(csv, '0', sizeof(csv));
  PlanetsHeader planets = {.last_image_num = 0};
  Reader reader;
  assert(reader_mem_init(&reader, csv, sizeof(csv)));
  assert(csv_to_planets(&reader, &planets) == SFError_StrOFlo);
  reader_destroy(&reader);
}

static void test_sky_csv_overflow(void)
{
  char csv[256];
  memset(csv, '0', sizeof(csv));
  SkyHeader sky = {0};
  Reader reader;
  assert(reader_mem_init(&reader, csv, sizeof(csv)));
  assert(csv_to_sky(&reader, &sky) == SFError_StrOFlo);
  reader_destroy(&reader);
}

void CSVImport_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "Apply CSV to sky header", test_csv_to_sky },
    { "Apply CSV to map tile header", test_csv_to_tiles },
    { "Apply CSV to planet header", test_csv_to_planets },
    { "Repair out-of-range map tile CSV values", test_tiles_csv_repairs },
    { "Repair out-of-range planet CSV values", test_planets_csv_repairs },
    { "Repair out-of-range sky CSV values", test_sky_csv_repairs },
    { "Reject oversized map tile CSV data", test_tiles_csv_overflow },
    { "Reject oversized planet CSV data", test_planets_csv_overflow },
    { "Reject oversized sky CSV data", test_sky_csv_overflow },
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
