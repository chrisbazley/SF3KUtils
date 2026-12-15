/*
 *  SFSkyEdit test: Inserting colour gradients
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

static SkyColour get_gradient_colour(int n)
{
  return int_to_colour(Colour - n);
}

static EditResult insert_gradient(Editor *const editor,
                                  PaletteEntry const palette[], int const number, SkyColour const start_col,
                                  SkyColour const end_col, bool const inc_start, bool const inc_end)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_insert_gradient(editor, palette, number, start_col, end_col,
          inc_start, inc_end);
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

static void test38(void)
{
  /* Insert gradient at caret */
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
    editor_set_caret_pos(&editor, cpos);

    select_count = bands_count = 0;

    assert(insert_gradient(&editor, palette, isize,
                           Colour, int_to_colour(Colour - (isize - 1)), true, true) == EditResult_Changed);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editor, cpos, cpos, cpos + isize, cpos + isize);

    check_caret(&editor, cpos + isize);

    check_plain_blocks_after_insert(&editor, cpos, isize,
      get_gradient_colour);

    editor_set_caret_pos(&editor, cpos);
    editor_set_selection_end(&editor, cpos + isize);

    select_count = bands_count = 0;
    assert(editor_insert_gradient(&editor, palette, isize,
                                  Colour, int_to_colour(Colour - (isize - 1)), true, true) == EditResult_Unchanged);
    check_replace_twice(&edit_sky, &editor, palette, cpos, 0, isize, get_gradient_colour);

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

static void test39(void)
{
  /* Replace selection with gradient */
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
    int const send = cpos + BlockSize;
    editor_set_caret_pos(&editor, cpos);
    editor_set_selection_end(&editor, send);

    select_count = bands_count = 0;

    assert(insert_gradient(&editor, palette, isize,
                           Colour, int_to_colour(Colour - (isize - 1)), true, true) == EditResult_Changed);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos,
      isize == BlockSize ? cpos + isize : NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editor, cpos, send, cpos + isize, cpos + isize);

    check_caret(&editor, cpos + isize);

    check_plain_blocks_after_replace(&editor, cpos, send - cpos, isize,
      get_gradient_colour);

    editor_set_caret_pos(&editor, cpos);
    editor_set_selection_end(&editor, cpos + isize);

    select_count = bands_count = 0;
    assert(editor_insert_gradient(&editor, palette, isize,
                                  Colour, int_to_colour(Colour - (isize - 1)), true, true) == EditResult_Unchanged);
    check_replace_twice(&edit_sky, &editor, palette, cpos, send - cpos, isize, get_gradient_colour);

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

static void test40(void)
{
  /* Insert gradient at end */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, NColourBands);


  select_count = bands_count = 0;

  assert(insert_gradient(&editor, blank_palette, BlockSize,
                         Colour, Colour, true, true) == EditResult_Unchanged);

  check_nop(&editor, blank_palette, NColourBands);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test41(void)
{
  /* Insert gradient overlapping end */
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

    int const cpos = NColourBands - 1;
    editor_set_caret_pos(&editor, cpos);

    select_count = bands_count = 0;

    assert(insert_gradient(&editor, palette, isize,
      Colour, int_to_colour(Colour - (isize - 1)), true, true) == EditResult_Changed);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editor, cpos, cpos, NColourBands, NColourBands);

    check_caret(&editor, NColourBands);
    check_plain_blocks_after_insert(&editor, cpos, isize, get_gradient_colour);

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

static void test42(void)
{
  /* Insert zero-length gradient */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, InsertPos);


  select_count = bands_count = 0;

  assert(insert_gradient(&editor, blank_palette, 0,
                         Colour, Colour, true, true) == EditResult_Unchanged);

  check_nop(&editor, blank_palette, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test43(void)
{
  /* Replace selection with zero-length gradient */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);

  int const del = NBlocks / 2;
  int const cpos = del * BlockSize;
  int const send = (del + 1) * BlockSize;
  editor_set_caret_pos(&editor, cpos);
  editor_set_selection_end(&editor, send);


  select_count = bands_count = 0;

  assert(insert_gradient(&editor, blank_palette, 0,
                         Colour, Colour, true, true) == EditResult_Changed);

  assert(select_count == 1);
  check_redraw_select(0, &editor, cpos, send, cpos, cpos);

  assert(bands_count == 1);
  check_redraw_bands(0, &edit_sky, cpos, NColourBands);

  check_caret(&editor, cpos);

  check_plain_blocks(&editor, cpos, BlockSize, -1, 0);
  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

void GradientInsert_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Insert gradient at caret", test38 },
    { "Replace selection with gradient", test39 },
    { "Insert gradient at end", test40 },
    { "Insert gradient overlapping end", test41 },
    { "Insert zero-length gradient", test42 },
    { "Replace selection with zero-length gradient", test43 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
