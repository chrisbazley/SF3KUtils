/*
 *  SFSkyEdit test: Shared editor test utilities
 *  Copyright (C) 2019 Christopher Bazley
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public Licence as published by
 *  the Free Software Foundation; either version 2 of the Licence, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public Licence for more details.
 *
 *  You should have received a copy of the GNU General Public Licence
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#undef NDEBUG

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

#include "Debug.h"
#include "MacroUtils.h"

#include "EdTestUtil.h"
#include "Tests.h"

enum {
  NCallbacks = NBlocks * NBlocks,
  NOffsetCallbacks = 16,
};

void check_select(Editor *const editor, int const a, int const b)
{
  int start = INT_MIN, end = INT_MIN;
  editor_get_selection_range(editor, &start, &end);
  assert(start == LOWEST(a, b));
  assert(end == HIGHEST(a, b));
}

void check_caret(Editor *const editor, int const pos)
{
  assert(editor_get_caret_pos(editor) == pos);
  check_select(editor, pos, pos);
}

int select_count;
static struct {
  Editor *editor;
  uint8_t old_low;
  uint8_t old_high;
  uint8_t new_low;
  uint8_t new_high;
} select_args[NCallbacks];

void redraw_select_cb(Editor *const editor, int const old_low,
  int const old_high, int const new_low, int const new_high)
{
  assert(editor != NULL);
  assert(old_low >= 0);
  assert(old_low <= old_high);
  assert(old_high <= NColourBands);
  assert(new_low >= 0);
  assert(new_low <= new_high);
  assert(new_high <= NColourBands);
  assert(new_low != old_low || new_high != old_high);
  assert(select_count >= 0);
  assert(select_count < NCallbacks);

  DEBUGF("Selection redraw %d: %p, %d..%d to %d..%d\n", select_count,
    (void *)editor, old_low, old_high, new_low, new_high);

  select_args[select_count].editor = editor;
  select_args[select_count].old_low = (uint8_t)old_low;
  select_args[select_count].old_high = (uint8_t)old_high;
  select_args[select_count].new_low = (uint8_t)new_low;
  select_args[select_count].new_high = (uint8_t)new_high;
  select_count++;
}

void check_redraw_select(int const n, Editor *const editor,
  int const old_start, int const old_end,
  int const new_start, int const new_end)
{
  assert(select_count > n);

  assert(select_args[n].editor == editor);
  assert(select_args[n].old_low == LOWEST(old_start, old_end));
  assert(select_args[n].old_high == HIGHEST(old_start, old_end));
  assert(select_args[n].new_low == LOWEST(new_start, new_end));
  assert(select_args[n].new_high == HIGHEST(new_start, new_end));
}

int bands_count;
static struct {
  EditSky *edit_sky;
  uint8_t start;
  uint8_t end;
} bands_args[NCallbacks];

void redraw_bands_cb(EditSky *const edit_sky, int start, int end)
{
  assert(edit_sky != NULL);
  assert(start >= 0);
  assert(start < end);
  assert(end <= NColourBands);
  assert(bands_count >= 0);
  assert(bands_count < NCallbacks);

  DEBUGF("Colours redraw %d: %p, %d..%d\n", bands_count,
    (void *)edit_sky, start, end);

  bands_args[bands_count].edit_sky = edit_sky;
  bands_args[bands_count].start = (uint8_t)start;
  bands_args[bands_count++].end = (uint8_t)end;
}

void check_redraw_bands(int const n, EditSky *const edit_sky,
  int const start, int const end)
{
  assert(bands_count > n);
  assert(bands_args[n].edit_sky == edit_sky);
  assert(bands_args[n].start == LOWEST(start, end));
  assert(bands_args[n].end == HIGHEST(start, end));
}

int render_offset_count;
static struct {
  EditSky *edit_sky;
} render_offset_args[NOffsetCallbacks];

void redraw_render_offset_cb(EditSky *const edit_sky)
{
  assert(edit_sky != NULL);
  assert(render_offset_count >= 0);
  assert(render_offset_count < NOffsetCallbacks);

  DEBUGF("Render offset redraw %d: %p\n", render_offset_count, (void *)edit_sky);
  render_offset_args[render_offset_count++].edit_sky = edit_sky;
}

void check_redraw_render_offset(int const n, EditSky *const edit_sky)
{
  assert(render_offset_count > n);
  assert(render_offset_args[n].edit_sky == edit_sky);
}

int stars_height_count;
static struct {
  EditSky *edit_sky;
} stars_height_args[NOffsetCallbacks];

void redraw_stars_height_cb(EditSky *const edit_sky)
{
  assert(edit_sky != NULL);
  assert(stars_height_count >= 0);
  assert(stars_height_count < NOffsetCallbacks);

  DEBUGF("Stars height redraw %d: %p\n", stars_height_count, (void *)edit_sky);
  stars_height_args[stars_height_count++].edit_sky = edit_sky;
}

void check_redraw_stars_height(int const n, EditSky *const edit_sky)
{
  assert(stars_height_count > n);
  assert(stars_height_args[n].edit_sky == edit_sky);
}

SkyColour int_to_colour(int const n)
{
  SkyColour colour = (SkyColour)n;
  assert(colour == n);
  return colour;
}

void set_plain_blocks(EditSky *const edit_sky, Editor *const editor)
{
  for (int n = 0; n < NBlocks; ++n)
  {
    int const cpos = n * BlockSize;
    int const send = (n + 1) * BlockSize;
    editor_set_caret_pos(editor, cpos);
    editor_set_selection_end(editor, send);

    select_count = bands_count = 0;

    if (n > 0) {
      assert(editor_set_plain(editor, int_to_colour(n * BlockColourGap)) == EditResult_Changed);
    } else {
      assert(editor_set_plain(editor, 0) == EditResult_Unchanged);
    }

    assert(select_count == 0);
    if (n > 0)
    {
      assert(bands_count >= 1);
      check_redraw_bands(bands_count-1, edit_sky, cpos, send);
    }
    else
    {
      assert(bands_count == 0);
    }

    check_select(editor, cpos, send);
  }
}

void get_all(Editor *const editor, SkyColour (* const dst)[NColourBands])
{
  Sky *const sky = editor_get_sky(editor);
  for (int pos = 0; pos < NColourBands; ++pos) {
    (*dst)[pos] = sky_get_colour(sky, pos);
  }
}

void check_plain_blocks(Editor *const editor,
  int const del, int const dsize, int const ins, int const isize)
{
  SkyColour dst[NColourBands];
  get_all(editor, &dst);

  for (int i = 0; i < NBlocks * BlockSize && i < NColourBands; ++i)
  {
    if (i == del && dsize > 0) {
      DEBUGF("Skip %d deleted colours at %d\n", dsize, i);
      i += dsize - 1;
      continue;
    }
    int adj = i;
    if (i >= del)
    {
      adj -= dsize; /* skip the deleted colours */
    }
    if (i >= ins)
    {
      adj += isize; /* skip the inserted colours */
      if (adj >= NColourBands) break;
    }
    int const expect = (i / BlockSize) * BlockColourGap;
    DEBUGF("%d (%d): %d (expect %d)\n", adj, i, dst[adj], expect);
    assert(dst[adj] == expect);
  }
}

void check_redraw_smooth(EditSky *const edit_sky, int const cpos, int const send)
{
  assert(bands_count == NSmoothBlocks - 1);
  int min = INT_MAX, max = INT_MIN;
  for (int n = 0; n < bands_count; ++n)
  {
    assert(bands_args[n].edit_sky == edit_sky);
    for (int o = 0; o < n; ++o) {
      assert(bands_args[n].start > bands_args[o].end ||
             bands_args[n].end < bands_args[o].start);
    }
    min = LOWEST(min, bands_args[n].start);
    max = HIGHEST(max, bands_args[n].end);
  }
  assert(min == cpos + 1);
  assert(max == send - 1);
}

void check_nop(Editor *const editor, PaletteEntry const *const palette, int const cpos)
{
  check_caret(editor, cpos);
  check_plain_blocks(editor, -1, 0, -1, 0);

  assert(editor_can_undo(editor));
  assert(!editor_undo(editor));

  check_caret(editor, cpos);
  check_plain_blocks(editor, -1, 0, -1, 0);

  assert(editor_can_redo(editor));
  assert(!editor_redo(editor, palette));
  assert(editor_can_undo(editor));

  assert(select_count == 0);
  assert(bands_count == 0);
  assert(render_offset_count == 0);
  assert(stars_height_count == 0);

  check_caret(editor, cpos);
  check_plain_blocks(editor, -1, 0, -1, 0);
}

void run_editor_tests(EditorTest const *tests, size_t num_tests)
{
  for (size_t count = 0; count < num_tests; ++count)
  {
#ifdef __SDCC
    printf("Test %zu", 1 + count);
    printf("/%zu : ", num_tests);
    puts(tests[count].name);
#else
    DEBUGF("Test %zu/%zu : %s\n", 1 + count, num_tests, tests[count].name);
#endif

    select_count = bands_count = render_offset_count = stars_height_count = 0;
    Fortify_EnterScope();
    tests[count].func();
    Fortify_LeaveScope();
  }
}
