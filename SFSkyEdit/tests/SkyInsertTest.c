/*
 *  SFSkyEdit test: Inserting whole skies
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

/* Local headers */
#include "BandTestUtil.h"
#include "Tests.h"

static const PaletteEntry blank_palette[NumColours] = {0};

static void make_sky(Sky *const sky)
{
  sky_init(sky);
  for (int n = 0; n < NColourBands; ++n)
  {
    sky_set_colour(sky, n, get_valid_colour(n));
  }
}

static EditResult insert_sky(Editor *const editor, Sky const *const src)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_insert_sky(editor, src);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(editor, -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);

  assert(editor_can_undo(editor));
  return r;
}

static void test29(void)
{
  /* Insert sky at caret */
  Sky src;
  make_sky(&src);
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);

  int const cpos = (NBlocks * BlockSize) / 2;
  editor_set_caret_pos(&editor, cpos);

  assert(insert_sky(&editor, &src) == EditResult_Changed);

  assert(bands_count == 1);
  check_redraw_bands(0, &edit_sky, cpos, NColourBands);

  assert(select_count == 1);
  check_redraw_select(0, &editor, cpos, cpos, cpos, NColourBands);

  check_select(&editor, cpos, NColourBands);

  check_plain_blocks_after_insert(&editor, cpos, NColourBands,
    get_valid_colour);

  bands_count = select_count = 0;

  assert(editor_insert_sky(&editor, &src) == EditResult_Unchanged);

  check_select(&editor, cpos, NColourBands);

  check_plain_blocks_after_insert(&editor, cpos, NColourBands,
    get_valid_colour);

  assert(editor_can_undo(&editor));
  assert(!editor_undo(&editor));

  check_select(&editor, cpos, NColourBands);

  check_plain_blocks_after_insert(&editor, cpos, NColourBands,
    get_valid_colour);

  assert(select_count == 0);
  assert(bands_count == 0);

  for (int u = 0; u < NUndoRedo; ++u)
  {
    bands_count = select_count = 0;

    assert(editor_can_undo(&editor));
    assert(editor_undo(&editor));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    check_caret(&editor, cpos);
    check_plain_blocks(&editor, -1, 0, -1, 0);

    bands_count = select_count = 0;

    assert(editor_can_redo(&editor));
    assert(editor_redo(&editor, blank_palette));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editor, cpos, cpos, cpos, NColourBands);

    check_select(&editor, cpos, NColourBands);
    check_plain_blocks_after_insert(&editor, cpos, NColourBands,
      get_valid_colour);
  }

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test30(void)
{
  /* Replace selection with sky */
  Sky src;
  make_sky(&src);
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);

  int const cpos = (NBlocks * BlockSize) / 2;
  int const send = cpos + BlockSize;
  editor_set_caret_pos(&editor, cpos);
  editor_set_selection_end(&editor, send);

  assert(insert_sky(&editor, &src) == EditResult_Changed);

  assert(bands_count == 1);
  check_redraw_bands(0, &edit_sky, cpos, NColourBands);

  assert(select_count == 1);
  check_redraw_select(0, &editor, cpos, send, cpos, NColourBands);

  check_select(&editor, cpos, NColourBands);

  check_plain_blocks_after_replace(&editor, cpos, send - cpos, NColourBands,
    get_valid_colour);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test31(void)
{
  /* Insert sky at end */
  Sky src;
  make_sky(&src);
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, NColourBands);

  assert(insert_sky(&editor, &src) == EditResult_Unchanged);
  check_nop(&editor, blank_palette, NColourBands);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

void SkyInsert_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Insert sky at caret", test29 },
    { "Replace selection with sky", test30 },
    { "Insert sky at end", test31 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
