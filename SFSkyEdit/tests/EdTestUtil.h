/*
 * SFSkyEdit test: Shared editor test utilities
 * Copyright (C) 2019 Christopher Bazley
 */

#ifndef EdTestUtil_h
#define EdTestUtil_h

#include <stddef.h>

#include "../Editor.h"

enum {
  BlockSize = 3,
  NBlocks = (NColourBands + BlockSize - 1) / BlockSize,
  BlockColourGap = BlockSize + (BlockSize / 2),
  NSmoothBlocks = 3,
};

#define Colour ((SkyColour)54)

typedef struct {
  char const *name;
  void (*func)(void);
} EditorTest;

extern int select_count, bands_count, render_offset_count, stars_height_count;

void check_select(Editor *const editor, int const a, int const b);
void check_caret(Editor *const editor, int const pos);
void redraw_select_cb(Editor *const editor, int const old_low,
  int const old_high, int const new_low, int const new_high);
void check_redraw_select(int const n, Editor *const editor,
  int const old_start, int const old_end,
  int const new_start, int const new_end);
void redraw_bands_cb(EditSky *const edit_sky, int start, int end);
void check_redraw_bands(int const n, EditSky *const edit_sky,
  int const start, int const end);
void redraw_render_offset_cb(EditSky *const edit_sky);
void check_redraw_render_offset(int const n, EditSky *const edit_sky);
void redraw_stars_height_cb(EditSky *const edit_sky);
void check_redraw_stars_height(int const n, EditSky *const edit_sky);
SkyColour int_to_colour(int const n);
void set_plain_blocks(EditSky *const edit_sky, Editor *const editor);
void get_all(Editor *const editor, SkyColour (* const dst)[NColourBands]);
void check_plain_blocks(Editor *const editor,
  int const del, int const dsize, int const ins, int const isize);
void check_redraw_smooth(EditSky *const edit_sky, int const cpos, int const send);

void check_nop(Editor *const editor, PaletteEntry const *const palette, int const cpos);

void run_editor_tests(EditorTest const *tests, size_t num_tests);

#endif /* EdTestUtil_h */
