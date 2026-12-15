/*
 * SFToSpr test: sky conversion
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
  SkyFileSize = 2 * sizeof(int32_t) + SkyBitmapSize,
  /* The sprite file omits the in-memory area's size word. */
  SkySpriteFileSize = (3 + 11) * sizeof(int32_t) + SkyBitmapSize,
  SkyExtendedSpriteFileSize = SkySpriteFileSize + 4 + 2 * sizeof(int32_t),
  RenderOffset = 73,
  StarsHeight = -41,
};

static uint8_t sky_data[SkyFileSize], result[SkyFileSize];
static uint8_t sprites[SkyExtendedSpriteFileSize];

long int make_sky(void *const buffer, size_t const size)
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

SFError from_sky(Reader *const reader, Writer *const writer,
                        ScanSpritesContext const *const context)
{
  return sprites_to_sky(reader, writer, &context->sky);
}

static void prepare_sky_context(ScanSpritesContext *const context)
{
  assert(!context->sky.got_hdr);
  context->sky.hdr.render_offset = RenderOffset;
  context->sky.hdr.min_stars_height = StarsHeight;
}

static void test_sky_round_trip(void)
{
  /* The extension must preserve both sky settings and all pixels. */
  long int const source_size = make_sky(sky_data, sizeof(sky_data));
  ScanSpritesContext context;
  check_round_trip(sky_data, (size_t)source_size, sky_to_sprites_ext,
                   from_sky, NULL, &context, sprites, sizeof(sprites),
                   result, sizeof(result));
  assert(context.sky.count == 1);
  assert(context.sky.got_hdr);
  assert(context.sky.hdr.render_offset == RenderOffset);
  assert(context.sky.hdr.min_stars_height == StarsHeight);
  assert(count_spr_types(&context) == 1);
}

static void test_sky_nonextended_round_trip(void)
{
  /* Supply the absent settings, then check the reconstructed sky file. */
  ScanSpritesContext context;
  long int const data_size = make_sky(sky_data, sizeof(sky_data));
  check_round_trip(sky_data, (size_t)data_size, sky_to_sprites,
                   from_sky, prepare_sky_context, &context,
                   sprites, SkySpriteFileSize, result, sizeof(result));
}

void SkyConv_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "Sky extended sprite round trip", test_sky_round_trip },
    { "Sky non-extended sprite round trip", test_sky_nonextended_round_trip },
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
