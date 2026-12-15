/*
 * SFToSpr test: sprite area scanning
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
#include "ConvTestUtil.h"
#include "../SFgfxconv.h"

#ifdef USE_OPTIONAL
#include "Optional.h"
#endif

static void test_scan_truncated_sprite_area(void)
{
  uint8_t sprite_data[1] = {0};
  Reader reader;
  ScanSpritesContext context;

  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, sprite_data, 0));
  assert(scan_sprite_file(&reader, &context) == SFError_Trunc);
  reader_destroy(&reader);
}

static void test_scan_negative_sprite_count(void)
{
  uint8_t sprite_data[32];
  Reader reader;
  Writer writer;
  ScanSpritesContext context;

  assert(writer_mem_init(&writer, sprite_data, sizeof(sprite_data)));
  assert(writer_fwrite_int32(-1, &writer));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(0, &writer));
  long int const len = finish_writer(&writer);
  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, sprite_data, (size_t)len));
  assert(scan_sprite_file(&reader, &context) == SFError_BadNumGFX);
  reader_destroy(&reader);
}

static void test_bad_sprite_area_offsets(void)
{
  uint8_t data[32];
  long int size = make_sprite_area(data, sizeof(data), 0, 15, 15, NULL, 0);
  check_scan_error(data, (size_t)size, SFError_BadDataOff);

  size = make_sprite_area(data, sizeof(data), 0, 17, 16, NULL, 0);
  check_scan_error(data, (size_t)size, SFError_BadDataOff);
}

static void test_truncated_sprite_area_fields(void)
{
  uint8_t data[32];
  Writer writer;
  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(0, &writer));
  long int size = finish_writer(&writer);
  check_scan_error(data, (size_t)size, SFError_Trunc);

  assert(writer_mem_init(&writer, data, sizeof(data)));
  assert(writer_fwrite_int32(0, &writer));
  assert(writer_fwrite_int32(16, &writer));
  size = finish_writer(&writer);
  check_scan_error(data, (size_t)size, SFError_Trunc);
}

static void test_empty_sprite_area(void)
{
  uint8_t data[32];
  long int const size = make_sprite_area(data, sizeof(data), 0, 16, 16,
                                         NULL, 0);
  Reader reader;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, data, (size_t)size));
  assert(scan_sprite_file(&reader, &context) == SFError_OK);
  assert(count_spr_types(&context) == 0);
  assert(!context.bad_sprite);
  reader_destroy(&reader);
}

static void test_unrecognised_sprite(void)
{
  uint8_t data[MapTileBitmapSize + 64];
  long int const size = make_one_tile_sprite(
                                             data, sizeof(data), "not_a_tile", 13, MapTileWidth / 4 - 1,
                                             MapTileHeight - 1, 0, 31);
  Reader reader;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, data, (size_t)size));
  assert(scan_sprite_file(&reader, &context) == SFError_OK);
  assert(context.bad_sprite);
  assert(strcmp(context.bad_name, "not_a_tile") == 0);
  assert(count_spr_types(&context) == 0);
  reader_destroy(&reader);
}

static void test_unknown_sprite_extension(void)
{
  /* An unrecognised extension must not prevent scanning. */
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
  /* Out-of-range settings in a known extension are repaired. */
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
  /* A known planet extension with a negative count is rejected. */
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

void SpriteScan_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "Scan truncated sprite area", test_scan_truncated_sprite_area },
    { "Scan negative sprite count", test_scan_negative_sprite_count },
    { "Reject bad sprite area offsets", test_bad_sprite_area_offsets },
    { "Reject truncated sprite area fields", test_truncated_sprite_area_fields },
    { "Scan an empty sprite area", test_empty_sprite_area },
    { "Record an unrecognised sprite", test_unrecognised_sprite },
    { "Ignore an unknown sprite extension", test_unknown_sprite_extension },
    { "Repair a sky sprite extension", test_repair_sky_extension },
    { "Reject a negative planet extension count",
      test_negative_planet_extension_count },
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
