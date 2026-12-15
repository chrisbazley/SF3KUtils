/*
 * SFToSpr test: planet conversion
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
  NumPlanets = 2,
  PlanetFileSize = 9 * sizeof(int32_t) + NumPlanets * 2 * PlanetBitmapSize,
  /* The sprite file omits the in-memory area's size word. */
  PlanetSpriteFileSize = 3 * sizeof(int32_t) +
                         NumPlanets * (11 * sizeof(int32_t) + PlanetSprBitmapSize),
  PlanetExtendedSpriteFileSize = PlanetSpriteFileSize + 4 +
                                 (1 + 2 * NumPlanets) * sizeof(int32_t),
  PaintX0 = -12,
  PaintY0 = -31,
  PaintX1 = -27,
  PaintY1 = -6,
};

long int make_planets(void *const buffer, size_t const size)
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

SFError from_planets(Reader *const reader, Writer *const writer,
                            ScanSpritesContext const *const context)
{
  return sprites_to_planets(reader, writer, &context->planets);
}

static void prepare_planets_context(ScanSpritesContext *const context)
{
  assert(!context->planets.got_hdr);
  context->planets.hdr.paint_coords[0] =
    (PlanetsPaintOffset){PaintX0, PaintY0};
  context->planets.hdr.paint_coords[1] =
    (PlanetsPaintOffset){PaintX1, PaintY1};
}

typedef struct
{
  uint8_t const *bytes;
  size_t size;
}
ExpectedOutput;

static size_t check_write(void const *const bytes, size_t const size, Writer *const writer)
{
  ExpectedOutput const *const expected = writer->data;
  assert(writer->fpos >= 0);
  assert((unsigned long)writer->fpos <= expected->size);
  size_t const pos = (size_t)writer->fpos;
  assert(size <= expected->size - pos);

  /* Like the memory writer, a write past the end fills the gap with zeros. */
  for (size_t i = (size_t)writer->flen; i < pos; ++i)
  {
    assert(expected->bytes[i] == 0);
  }
  assert(memcmp(bytes, expected->bytes + pos, size) == 0);
  return size;
}

static bool check_output_length(Writer *const writer)
{
  ExpectedOutput const *const expected = writer->data;
  return writer->flen == (long int)expected->size;
}

/* Check the decoded bytes against the unchanged input, without storing a
   second copy of the planet file. */
static void check_planet_round_trip(bool const extended,
                                    ScanSpritesContext *const context)
{
  static uint8_t planet_data[PlanetFileSize];
  size_t const sprite_capacity = extended ? PlanetExtendedSpriteFileSize :
                                            PlanetSpriteFileSize;
  _Optional uint8_t *const sprites = malloc(sprite_capacity);
  assert(sprites);

  Reader reader;
  Writer writer;
  long int const source_size = make_planets(planet_data, sizeof(planet_data));
  assert(reader_mem_init(&reader, planet_data, (size_t)source_size));
  assert(writer_mem_init(&writer, &*sprites, sprite_capacity));
  assert((extended ? planets_to_sprites_ext : planets_to_sprites)(&reader, &writer) ==
         SFError_OK);
  long int const sprites_size = finish_writer(&writer);
  reader_destroy(&reader);

  memset(context, 0xa5, sizeof(*context));
  assert(reader_mem_init(&reader, &*sprites, (size_t)sprites_size));
  assert(scan_sprite_file(&reader, context) == SFError_OK);
  reader_destroy(&reader);
  if (!extended)
  {
    prepare_planets_context(context);
  }

  assert(reader_mem_init(&reader, &*sprites, (size_t)sprites_size));
  static WriterFns const check_fns = {check_write, check_output_length};
  ExpectedOutput expected = {planet_data, (size_t)source_size};
  writer_internal_init(&writer, &check_fns, &expected);
  assert(from_planets(&reader, &writer, context) == SFError_OK);
  assert(finish_writer(&writer) == source_size);
  reader_destroy(&reader);
  free(sprites);
}

static void test_planets_round_trip(void)
{
  /* The extension must preserve the paint offsets as well as the planet pixels. */
  ScanSpritesContext context;
  check_planet_round_trip(true, &context);
  assert(context.planets.count == NumPlanets);
  assert(context.planets.got_hdr);
  assert(context.planets.hdr.last_image_num == NumPlanets - 1);
  assert(count_spr_types(&context) == 1);
}

static void test_planets_nonextended_round_trip(void)
{
  /* Supply the missing paint offsets, then compare the entire decoded file. */
  ScanSpritesContext context;
  check_planet_round_trip(false, &context);
}

void PlanetConv_tests(void)
{
  static const struct
  {
    char const *test_name;
    void (*test_func)(void);
  }
  unit_tests[] =
  {
    { "Planet extended sprite round trip", test_planets_round_trip },
    { "Planet non-extended sprite round trip",
      test_planets_nonextended_round_trip },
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
