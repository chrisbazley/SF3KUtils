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
