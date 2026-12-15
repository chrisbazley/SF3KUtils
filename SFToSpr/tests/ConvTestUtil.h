/*
 * SFToSpr test: shared graphics conversion test utilities
 * Copyright (C) 2026 Christopher Bazley
 */

#ifndef ConvTestUtil_h
#define ConvTestUtil_h

#include <stddef.h>
#include <stdint.h>
#include "Writer.h"
#include "../SFError.h"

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

#endif /* ConvTestUtil_h */
