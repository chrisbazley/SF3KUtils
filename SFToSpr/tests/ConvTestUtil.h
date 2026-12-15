/*
 * SFToSpr test: shared graphics conversion test utilities
 * Copyright (C) 2026 Christopher Bazley
 */

#ifndef ConvTestUtil_h
#define ConvTestUtil_h

#include <stddef.h>
#include <stdint.h>
#include "Writer.h"
#include "Macros.h"
#include "../SFgfxconv.h"

long int finish_writer(Writer *writer);
long int make_sprite_area(uint8_t *buffer, size_t size,
                                 int32_t count, int32_t first,
                                 int32_t used,
                                 _Optional uint8_t const *extension,
                                 size_t extension_size);
long int make_one_tile_sprite(void *buffer, size_t size,
                                     char const *name, int32_t type,
                                     int32_t width, int32_t height,
                                     int32_t left_bit,
                                     int32_t right_bit);

void check_scan_error(void const *data, size_t size, SFError expected);

typedef SFError ToSpritesFn(Reader *, Writer *);
typedef SFError FromSpritesFn(Reader *, Writer *, ScanSpritesContext const *);
typedef void PrepareContextFn(ScanSpritesContext *);

enum { NumTiles = 3 };

uint8_t conv_test_pixel(int image, int x, int y);
long int make_tiles(void *buffer, size_t size);
long int make_sky(void *buffer, size_t size);
long int make_planets(void *buffer, size_t size);
SFError from_planets(Reader *reader, Writer *writer, ScanSpritesContext const *context);
SFError from_sky(Reader *reader, Writer *writer, ScanSpritesContext const *context);
SFError from_tiles(Reader *reader, Writer *writer, ScanSpritesContext const *context);
void check_bytes(void const *expected, size_t expected_size,
                 void const *actual, size_t actual_size);
void check_round_trip(void const *source, size_t source_size,
                      ToSpritesFn *to_sprites, FromSpritesFn *from_sprites,
                      _Optional PrepareContextFn *prepare_context,
                      ScanSpritesContext *context,
                      void *sprites, size_t sprites_capacity,
                      void *result, size_t result_capacity);

#endif /* ConvTestUtil_h */
