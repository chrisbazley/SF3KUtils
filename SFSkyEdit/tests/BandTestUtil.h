/*
 * SFSkyEdit test: Shared colour band test utilities
 * Copyright (C) 2019 Christopher Bazley
 */

#ifndef BandTestUtil_h
#define BandTestUtil_h

#include "PalEntry.h"

#include "EdTestUtil.h"

enum {
  NumColours = 256,
  InsertPos = 9,
  MaxInsertLen = 9,
  FortifyAllocationLimit = 2048,
  NUndoRedo = 2,
};

#define StartCol ((SkyColour)170)

void check_one_block(Editor *const editor, int const cpos,
  int const isize, SkyColour (* const getter)(int));
void check_plain_blocks_after_replace(Editor *const editor,
  int const ins, int const dsize, int const isize, SkyColour (* const getter)(int));
void pal_init(PaletteEntry (*const pal)[NumColours]);
SkyColour get_valid_colour(int const n);
SkyColour get_plain_colour(int const n);

void check_plain_blocks_after_insert(Editor *const editor,
  int const ins, int const size, SkyColour (* const getter)(int));
void check_replace_twice(EditSky *const edit_sky, Editor *const editor,
  PaletteEntry const *const palette, int const cpos, int const dsize,
  int const isize, SkyColour (* const getter)(int));

#endif /* BandTestUtil_h */
