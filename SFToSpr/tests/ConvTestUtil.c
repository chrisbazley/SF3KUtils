/*
 * SFToSpr test: shared graphics conversion test utilities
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

#include "ConvTestUtil.h"
#include "../SFgfxconv.h"

#ifdef USE_OPTIONAL
#include "Optional.h"
#endif

long int finish_writer(Writer *const writer)
{
  assert(!writer_ferror(writer));
  long int const len = writer_destroy(writer);
  assert(len >= 0);
  return len;
}

long int make_sprite_area(uint8_t *const buffer, size_t const size,
                                 int32_t const count, int32_t const first,
                                 int32_t const used,
                                 _Optional uint8_t const *const extension,
                                 size_t const extension_size)
{
  Writer writer;
  assert(writer_mem_init(&writer, buffer, size));
  assert(writer_fwrite_int32(count, &writer));
  assert(writer_fwrite_int32(first, &writer));
  assert(writer_fwrite_int32(used, &writer));
  if (extension)
  {
    assert(writer_fwrite(&*extension, extension_size, 1, &writer) == 1);
  }
  return finish_writer(&writer);
}

long int make_one_tile_sprite(void *const buffer, size_t const size,
                                     char const *const name, int32_t const type,
                                     int32_t const width, int32_t const height,
                                     int32_t const left_bit,
                                     int32_t const right_bit)
{
  enum { HeaderSize = 44, AreaHeaderSize = 16 };
  int32_t const sprite_size = HeaderSize + MapTileBitmapSize;
  char name_buffer[12];
  Writer writer;

  assert(strlen(name) <= sizeof(name_buffer));
  strncpy(name_buffer, name, sizeof(name_buffer));
  assert(writer_mem_init(&writer, buffer, size));
  assert(writer_fwrite_int32(1, &writer));
  assert(writer_fwrite_int32(AreaHeaderSize, &writer));
  assert(writer_fwrite_int32(AreaHeaderSize + sprite_size, &writer));
  assert(writer_fwrite_int32(sprite_size, &writer));
  assert(writer_fwrite(name_buffer, sizeof(name_buffer), 1, &writer) == 1);
  assert(writer_fwrite_int32(width, &writer));
  assert(writer_fwrite_int32(height, &writer));
  assert(writer_fwrite_int32(left_bit, &writer));
  assert(writer_fwrite_int32(right_bit, &writer));
  assert(writer_fwrite_int32(HeaderSize, &writer));
  assert(writer_fwrite_int32(HeaderSize, &writer));
  assert(writer_fwrite_int32(type, &writer));
  for (int i = 0; i < MapTileBitmapSize; ++i)
  {
    assert(writer_fputc(i, &writer) != EOF);
  }
  return finish_writer(&writer);
}

void check_scan_error(void const *const data, size_t const size,
                             SFError const expected)
{
  Reader reader;
  ScanSpritesContext context;
  memset(&context, 0xa5, sizeof(context));
  assert(reader_mem_init(&reader, data, size));
  assert(scan_sprite_file(&reader, &context) == expected);
  reader_destroy(&reader);
}


uint8_t conv_test_pixel(int const image, int const x, int const y)
{
  return (uint8_t)(17 + image * 53 + x * 7 + y * 11);
}

void check_bytes(void const *const expected, size_t const expected_size,
                        void const *const actual, size_t const actual_size)
{
  assert(expected_size == actual_size);

  Reader expected_reader, actual_reader;
  assert(reader_mem_init(&expected_reader, expected, expected_size));
  assert(reader_mem_init(&actual_reader, actual, actual_size));

  for (size_t i = 0; i < expected_size; ++i)
  {
    assert(reader_fgetc(&expected_reader) == reader_fgetc(&actual_reader));
  }
  assert(reader_fgetc(&expected_reader) == EOF);
  assert(reader_fgetc(&actual_reader) == EOF);
  assert(!reader_ferror(&expected_reader));
  assert(!reader_ferror(&actual_reader));
  reader_destroy(&expected_reader);
  reader_destroy(&actual_reader);
}

void check_round_trip(void const *const source, size_t const source_size,
                      ToSpritesFn *const to_sprites,
                      FromSpritesFn *const from_sprites,
                      _Optional PrepareContextFn *const prepare_context,
                      ScanSpritesContext *const context,
                      void *const sprites, size_t const sprites_capacity,
                      void *const result, size_t const result_capacity)
{
  Reader reader;
  Writer writer;

  assert(reader_mem_init(&reader, source, source_size));
  assert(writer_mem_init(&writer, sprites, sprites_capacity));
  assert(to_sprites(&reader, &writer) == SFError_OK);
  long int const sprites_size = finish_writer(&writer);
  reader_destroy(&reader);

  memset(context, 0xa5, sizeof(*context));
  assert(reader_mem_init(&reader, sprites, (size_t)sprites_size));
  assert(scan_sprite_file(&reader, context) == SFError_OK);
  reader_destroy(&reader);
  if (prepare_context)
  {
    prepare_context(context);
  }

  assert(reader_mem_init(&reader, sprites, (size_t)sprites_size));
  assert(writer_mem_init(&writer, result, result_capacity));
  assert(from_sprites(&reader, &writer, context) == SFError_OK);
  long int const result_size = finish_writer(&writer);
  reader_destroy(&reader);

  check_bytes(source, source_size, result, (size_t)result_size);
}
