/*
 *  SFSkyEdit test: In-place colour edits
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

/* ANSI library files */
#include <assert.h>
#include <limits.h>

/* My library files */
#include "MacroUtils.h"
#include "Debug.h"
#include "PalEntry.h"

/* Local headers */
#include "BandTestUtil.h"
#include "Tests.h"

static const PaletteEntry blank_palette[NumColours] = {0};

static SkyColour get_smooth_colour(int const n)
{
  int const smooth = NBlocks / 2;
  return int_to_colour(n + ((smooth - 1) * BlockColourGap));
}

static SkyColour get_interp_colour(int const n)
{
  return int_to_colour(StartCol + n);
}

static void check_set_select_twice(EditSky *const edit_sky, Editor *const editor,
                                   PaletteEntry const *const palette, int const cpos, int const isize,
                                   SkyColour (* const getter)(int))
{
  /* You only check set select twice, Mister Bond. */
  assert(bands_count == 0);
  assert(select_count == 0);

  check_plain_blocks_after_replace(editor, cpos, isize, isize, getter);
  check_select(editor, cpos, cpos + isize);

  assert(editor_can_undo(editor));
  assert(!editor_undo(editor));

  assert(bands_count == 0);
  assert(select_count == 0);

  check_plain_blocks_after_replace(editor, cpos, isize, isize, getter);
  check_select(editor, cpos, cpos + isize);

  assert(editor_can_redo(editor));
  assert(!editor_redo(editor, palette));

  assert(bands_count == 0);
  assert(select_count == 0);

  check_plain_blocks_after_replace(editor, cpos, isize, isize, getter);
  check_select(editor, cpos, cpos + isize);

  assert(!editor_undo(editor));

  for (int u = 0; u < NUndoRedo; ++u)
  {
    assert(bands_count == 0);

    assert(editor_can_undo(editor));
    assert(editor_undo(editor));

    assert(bands_count == 1);
    check_redraw_bands(0, edit_sky, cpos, cpos + isize);
    bands_count = 0;

    check_plain_blocks(editor, -1, 0, -1, 0);
    check_select(editor, cpos, cpos + isize);

    assert(editor_can_redo(editor));
    assert(editor_redo(editor, palette));

    assert(bands_count == 1);
    check_redraw_bands(0, edit_sky, cpos, cpos + isize);
    bands_count = 0;

    check_plain_blocks_after_replace(editor, cpos, isize, isize, getter);
    check_select(editor, cpos, cpos + isize);
  }

  assert(select_count == 0);
  assert(render_offset_count == 0);
  assert(stars_height_count == 0);
}

static EditResult set_plain(Editor *const editor, SkyColour const colour)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_set_plain(editor, colour);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    assert(select_count == 0);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(bands_count == 0);
    check_plain_blocks(editor, -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);
  return r;
}

static void test14(void)
{
  /* Set plain at caret */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, InsertPos);

  assert(set_plain(&editor, Colour) == EditResult_Unchanged);
  check_nop(&editor, blank_palette, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test15(void)
{
  /* Set plain selection */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
      redraw_stars_height_cb);

    Editor editor;
    editor_init(&editor, &edit_sky,
      redraw_select_cb);

    set_plain_blocks(&edit_sky, &editor);

    int const cpos = (NBlocks * BlockSize) / 2;
    int const send = cpos + isize;
    assert(editor_set_caret_pos(&editor, cpos));
    assert(editor_set_selection_end(&editor, send));

    assert(set_plain(&editor, Colour) == EditResult_Changed);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, send);
    bands_count = 0;

    check_plain_blocks_after_replace(&editor, cpos, isize, isize, get_plain_colour);
    check_select(&editor, cpos, send);

    assert(editor_set_plain(&editor, Colour) == EditResult_Unchanged);
    check_set_select_twice(&edit_sky, &editor, blank_palette, cpos, isize, get_plain_colour);

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

static EditResult interpolate(Editor *const editor, PaletteEntry const palette[],
  SkyColour const start_col, SkyColour const end_col)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_interpolate(editor, palette, start_col, end_col);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    assert(select_count == 0);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(bands_count == 0);
    check_plain_blocks(editor, -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);
  return r;
}

static void test16(void)
{
  /* Interpolate at caret */
  PaletteEntry palette[NumColours];
  pal_init(&palette);

  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, InsertPos);

  assert(interpolate(&editor, palette, NumColours - 1, 0) == EditResult_Unchanged);
  check_nop(&editor, palette, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

/* SDCC bug #4354 passes the wrong struct value during redo on Z80. */
#ifndef __SDCC_z80
static void test17(void)
{
  /* Interpolate selection */
  PaletteEntry palette[NumColours];
  pal_init(&palette);

  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
      redraw_stars_height_cb);

    Editor editor;
    editor_init(&editor, &edit_sky,
      redraw_select_cb);

    set_plain_blocks(&edit_sky, &editor);

    int const cpos = (NBlocks * BlockSize) / 2;
    int const send = cpos + isize;
    editor_set_caret_pos(&editor, cpos);
    editor_set_selection_end(&editor, send);

    assert(interpolate(&editor, palette, StartCol,
                       int_to_colour(StartCol + isize - 1)) == EditResult_Changed);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, send);
    bands_count = 0;

    check_plain_blocks_after_replace(&editor, cpos, isize, isize,
      get_interp_colour);

    check_select(&editor, cpos, send);

    assert(editor_interpolate(&editor, palette, StartCol,
                              int_to_colour(StartCol + isize - 1)) == EditResult_Unchanged);

    check_set_select_twice(&edit_sky, &editor, palette, cpos, isize, get_interp_colour);

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}
#endif

static void test18(void)
{
  /* Smooth at caret */
  PaletteEntry palette[NumColours];
  pal_init(&palette);

  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, InsertPos);

  select_count = bands_count = 0;

  assert(editor_smooth(&editor, palette) == EditResult_Unchanged);

  check_nop(&editor, palette, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test19(void)
{
  /* Smooth selection */
  PaletteEntry palette[NumColours];
  pal_init(&palette);

  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);

  int const smooth = NBlocks / 2;
  int const cpos = (smooth - 1) * BlockSize;
  int const send = (smooth - 1 + NSmoothBlocks) * BlockSize;
  int const isize = send - cpos;
  editor_set_caret_pos(&editor, cpos);
  editor_set_selection_end(&editor, send);

  select_count = bands_count = 0;

  unsigned long limit;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    EditResult const r = editor_smooth(&editor, palette);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    assert(select_count == 0);

    if (r != EditResult_NoMem)
    {
      assert(r == EditResult_Changed);
      break;
    }

    assert(bands_count == 0);
    check_plain_blocks(&editor, -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);

  check_redraw_smooth(&edit_sky, cpos, send);
  bands_count = 0;

  check_plain_blocks_after_replace(&editor, cpos, isize, isize, get_smooth_colour);
  check_select(&editor, cpos, send);

  assert(editor_smooth(&editor, palette) == EditResult_Unchanged);

  check_plain_blocks_after_replace(&editor, cpos, isize, isize, get_smooth_colour);
  check_select(&editor, cpos, send);

  assert(editor_can_undo(&editor));
  assert(!editor_undo(&editor));

  check_plain_blocks_after_replace(&editor, cpos, isize, isize, get_smooth_colour);
  check_select(&editor, cpos, send);

  assert(editor_can_redo(&editor));
  assert(!editor_redo(&editor, palette));

  check_plain_blocks_after_replace(&editor, cpos, isize, isize, get_smooth_colour);
  check_select(&editor, cpos, send);

  assert(!editor_undo(&editor));

  for (int u = 0; u < NUndoRedo; ++u)
  {
    assert(bands_count == 0);

    assert(editor_can_undo(&editor));
    assert(editor_undo(&editor));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, send);
    bands_count = 0;

    check_plain_blocks(&editor, -1, 0, -1, 0);
    check_select(&editor, cpos, send);

    assert(editor_can_redo(&editor));
    assert(editor_redo(&editor, palette));

    check_redraw_smooth(&edit_sky, cpos, send);
    bands_count = 0;

    check_plain_blocks_after_replace(&editor, cpos, isize, isize, get_smooth_colour);
    check_select(&editor, cpos, send);
  }

  assert(select_count == 0);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

void BandEdit_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Set plain at caret", test14 },
    { "Set plain selection", test15 },
    { "Interpolate at caret", test16 },
#ifndef __SDCC_z80
    { "Interpolate selection", test17 },
#endif
    { "Smooth at caret", test18 },
    { "Smooth selection", test19 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
