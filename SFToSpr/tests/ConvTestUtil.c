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

