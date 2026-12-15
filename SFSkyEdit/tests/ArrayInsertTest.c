/*
 *  SFSkyEdit test: Inserting arrays of colours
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

enum {
  Editor_Destination,
  Editor_High,
  Editor_Middle,
  Editor_Low,
  Editor_Count
};

static const PaletteEntry blank_palette[NumColours] = {0};

static int get_invalid_colour(int const n)
{
  return n % 2 ? Colour + n : -n - 1;
}

static SkyColour get_validated_colour(int const n)
{
  int const expected = get_invalid_colour(n);
  return int_to_colour(expected < 0 ? 0 : expected);
}

static EditResult insert_array(Editor *const editor, int const isize,
  int const *const src, bool *const is_valid)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_insert_array(editor, isize, src, is_valid);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    if (r != EditResult_NoMem)
    {
      assert(is_valid);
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

static void test22(void)
{
  /* Insert array at caret */
  int src[MaxInsertLen];
  for (int n = 0; n < MaxInsertLen; ++n)
  {
    src[n] = get_valid_colour(n);
  }

  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
      redraw_stars_height_cb);

    Editor editors[Editor_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Editor_Destination]);

    int const cpos = (NBlocks * BlockSize) / 2;
    editor_set_caret_pos(&editors[Editor_Destination], cpos);
    editor_set_caret_pos(&editors[Editor_High], cpos + 1);
    editor_set_caret_pos(&editors[Editor_Low], cpos - 1);

    bool is_valid = false;
    assert(insert_array(&editors[Editor_Destination], isize, src, &is_valid) == EditResult_Changed);
    assert(is_valid);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 2);
    check_redraw_select(0, &editors[Editor_High], cpos + 1, cpos + 1,
      cpos + 1 + isize, cpos + 1 + isize);

    check_redraw_select(select_count-1, &editors[Editor_Destination], cpos, cpos,
      cpos, cpos + isize);

    check_select(&editors[Editor_Destination], cpos, cpos + isize);
    check_caret(&editors[Editor_High], cpos + 1 + isize);
    check_caret(&editors[Editor_Low], cpos - 1);

    check_plain_blocks_after_insert(&editors[Editor_Destination],
      cpos, isize, get_valid_colour);

    bands_count = select_count = 0;

    assert(editor_insert_array(&editors[Editor_Destination], isize, src,
      &is_valid) == EditResult_Unchanged);

    check_select(&editors[Editor_Destination], cpos, cpos + isize);
    check_caret(&editors[Editor_High], cpos + 1 + isize);
    check_caret(&editors[Editor_Low], cpos - 1);

    check_plain_blocks_after_insert(&editors[Editor_Destination],
      cpos, isize, get_valid_colour);

    assert(editor_can_undo(&editors[Editor_Destination]));
    assert(!editor_undo(&editors[Editor_Destination]));

    check_select(&editors[Editor_Destination], cpos, cpos + isize);
    check_caret(&editors[Editor_High], cpos + 1 + isize);
    check_caret(&editors[Editor_Low], cpos - 1);

    check_plain_blocks_after_insert(&editors[Editor_Destination],
      cpos, isize, get_valid_colour);

    assert(select_count == 0);
    assert(bands_count == 0);

    for (int u = 0; u < NUndoRedo; ++u)
    {
      bands_count = select_count = 0;

      assert(editor_can_undo(&editors[Editor_Destination]));
      assert(editor_undo(&editors[Editor_Destination]));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, cpos, NColourBands);

      assert(select_count == 2);
      check_redraw_select(0, &editors[Editor_High], cpos + 1 + isize, cpos + 1 + isize, cpos + 1, cpos + 1);
      check_redraw_select(1, &editors[Editor_Destination], cpos, cpos + isize, cpos, cpos);

      check_caret(&editors[Editor_Destination], cpos);
      check_caret(&editors[Editor_High], cpos + 1);
      check_caret(&editors[Editor_Low], cpos - 1);

      check_plain_blocks(&editors[Editor_Destination], -1, 0, -1, 0);

      bands_count = select_count = 0;

      assert(editor_can_redo(&editors[Editor_Destination]));
      assert(editor_redo(&editors[Editor_Destination], blank_palette));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, cpos, NColourBands);
      bands_count = 0;

      assert(select_count == 2);
      check_redraw_select(0, &editors[Editor_High], cpos + 1, cpos + 1, cpos + 1 + isize, cpos + 1 + isize);
      check_redraw_select(1, &editors[Editor_Destination], cpos, cpos, cpos, cpos + isize);

      check_select(&editors[Editor_Destination], cpos, cpos + isize);
      check_caret(&editors[Editor_High], cpos + 1 + isize);
      check_caret(&editors[Editor_Low], cpos - 1);

      check_plain_blocks_after_insert(&editors[Editor_Destination],
        cpos, isize, get_valid_colour);
    }

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static void test23(void)
{
  /* Replace selection with array */
  int src[MaxInsertLen];
  for (int n = 0; n < MaxInsertLen; ++n)
  {
    src[n] = get_valid_colour(n);
  }

  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
      redraw_stars_height_cb);

    Editor editors[Editor_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Editor_Destination]);

    int const cpos = (NBlocks * BlockSize) / 2;
    int const send = cpos + BlockSize;
    editor_set_caret_pos(&editors[Editor_Destination], cpos);
    editor_set_selection_end(&editors[Editor_Destination], send);

    editor_set_caret_pos(&editors[Editor_High], send);
    editor_set_selection_end(&editors[Editor_High], send + BlockSize);

    int const cpos2 = (cpos + send) / 2;
    editor_set_caret_pos(&editors[Editor_Middle], cpos2);
    editor_set_selection_end(&editors[Editor_Middle], cpos2 + BlockSize);

    editor_set_caret_pos(&editors[Editor_Low], cpos - BlockSize);
    editor_set_selection_end(&editors[Editor_Low], cpos);

    bool is_valid = false;
    assert(insert_array(&editors[Editor_Destination], isize, src, &is_valid) ==
      EditResult_Changed);
    assert(is_valid);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky,
      cpos, isize == BlockSize ? cpos + isize : NColourBands);

    assert(select_count >= 2); /* equal sized replacement */
    /* Two adjusted selections overlap their original (4 redraws) and
       two do not (2 redraws). */
    assert(select_count <= 6);
    if (send - cpos != isize)
    {
      check_redraw_select(select_count-1, &editors[Editor_Destination],
        cpos, send, cpos, cpos + isize);
    }

    check_select(&editors[Editor_Destination], cpos, cpos + isize);
    check_select(&editors[Editor_High], cpos + isize,
      cpos + isize + BlockSize);
    check_select(&editors[Editor_Middle], cpos + isize, cpos2 + isize);
    check_select(&editors[Editor_Low], cpos - BlockSize,
      cpos + isize);

    check_plain_blocks_after_replace(&editors[Editor_Destination],
      cpos, send - cpos, isize, get_valid_colour);

    assert(editor_insert_array(&editors[Editor_Destination], isize, src, &is_valid) ==
      EditResult_Unchanged);
    assert(is_valid);

    check_select(&editors[Editor_Destination], cpos, cpos + isize);
    check_select(&editors[Editor_High], cpos + isize,
      cpos + isize + BlockSize);
    check_select(&editors[Editor_Middle], cpos + isize, cpos2 + isize);
    check_select(&editors[Editor_Low], cpos - BlockSize,
      cpos + isize);

    check_plain_blocks_after_replace(&editors[Editor_Destination],
      cpos, send - cpos, isize, get_valid_colour);

    assert(editor_can_undo(&editors[Editor_Destination]));
    assert(!editor_undo(&editors[Editor_Destination]));

    for (int u = 0; u < NUndoRedo; ++u)
    {
      bands_count = select_count = 0;

      assert(editor_can_undo(&editors[Editor_Destination]));
      assert(editor_undo(&editors[Editor_Destination]));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky,
        cpos, isize == BlockSize ? cpos + isize : NColourBands);

      check_select(&editors[Editor_Destination], cpos, send);
      check_select(&editors[Editor_High], send, send + BlockSize);
      check_select(&editors[Editor_Middle], send, cpos2 + BlockSize);
      check_select(&editors[Editor_Low], cpos - BlockSize, send);

      check_plain_blocks(&editors[Editor_Destination], -1, 0, -1, 0);

      bands_count = select_count = 0;

      assert(editor_can_redo(&editors[Editor_Destination]));
      assert(editor_redo(&editors[Editor_Destination], blank_palette));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky,
        cpos, isize == BlockSize ? cpos + isize : NColourBands);

      check_select(&editors[Editor_Destination], cpos, cpos + isize);
      check_select(&editors[Editor_High], cpos + isize,
        cpos + isize + BlockSize);
      check_select(&editors[Editor_Middle], cpos + isize, cpos2 + isize);
      check_select(&editors[Editor_Low], cpos - BlockSize,
        cpos + isize);

      check_plain_blocks_after_replace(&editors[Editor_Destination],
        cpos, send - cpos, isize, get_valid_colour);
    }

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static void test24(void)
{
  /* Insert array at end */
  int src[MaxInsertLen];
  for (int n = 0; n < MaxInsertLen; ++n)
  {
    src[n] = get_valid_colour(n);
  }

  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
      redraw_stars_height_cb);

    Editor editor;
    editor_init(&editor, &edit_sky,
      redraw_select_cb);

    set_plain_blocks(&edit_sky, &editor);
    editor_set_caret_pos(&editor, NColourBands);

    bool is_valid = false;
    assert(insert_array(&editor, isize, src, &is_valid) == EditResult_Unchanged);
    assert(is_valid);
    check_nop(&editor, blank_palette, NColourBands);

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

static void test25(void)
{
  /* Insert array overlapping end */
  int src[MaxInsertLen];
  for (int n = 0; n < MaxInsertLen; ++n)
  {
    src[n] = get_valid_colour(n);
  }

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

    bool is_valid = false;
    assert(insert_array(&editor, isize, src, &is_valid) == EditResult_Changed);
    assert(is_valid);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editor, cpos, cpos, cpos, NColourBands);

    check_select(&editor, cpos, NColourBands);
    check_plain_blocks_after_insert(&editor, cpos, isize, get_valid_colour);

    for (int u = 0; u < NUndoRedo; ++u)
    {
      bands_count = select_count = 0;

      assert(editor_can_undo(&editor));
      assert(editor_undo(&editor));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, cpos, NColourBands);

      assert(select_count == 1);
      check_redraw_select(0, &editor, cpos, NColourBands, cpos, cpos);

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
      check_plain_blocks_after_insert(&editor, cpos, isize, get_valid_colour);
    }

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

static void test26(void)
{
  /* Insert zero-length array */
  int src[MaxInsertLen] = {0};
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, InsertPos);

  bool is_valid = false;
  assert(insert_array(&editor, 0, src, &is_valid) == EditResult_Unchanged);
  assert(is_valid);
  check_nop(&editor, blank_palette, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test27(void)
{
  /* Replace selection with zero-length array */
  int src[MaxInsertLen];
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

  bool is_valid = false;
  assert(insert_array(&editor, 0, src, &is_valid) == EditResult_Changed);
  assert(is_valid);

  assert(bands_count == 1);
  check_redraw_bands(0, &edit_sky, cpos, NColourBands);

  assert(select_count == 1);
  check_redraw_select(0, &editor, cpos, send, cpos, cpos);

  check_plain_blocks(&editor, cpos, BlockSize, -1, 0);
  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test28(void)
{
  /* Insert invalid array at caret */
  int src[MaxInsertLen] = {0};
  for (int n = 0; n < MaxInsertLen; ++n)
  {
    src[n] = get_invalid_colour(n);
  }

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

    bool is_valid = true;
    assert(insert_array(&editor, isize, src, &is_valid) == EditResult_Changed);
    assert(!is_valid);

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editor, cpos, cpos, cpos, cpos + isize);

    check_plain_blocks_after_insert(&editor, cpos, isize,
      get_validated_colour);

    assert(editor_can_undo(&editor));

    bands_count = select_count = 0;

    is_valid = true;
    assert(editor_insert_array(&editor, isize, src, &is_valid) ==
      EditResult_Unchanged);
    assert(!is_valid);

    assert(select_count == 0);
    assert(bands_count == 0);

    check_plain_blocks_after_insert(&editor, cpos, isize,
      get_validated_colour);

    assert(editor_can_undo(&editor));
    assert(!editor_undo(&editor));

    assert(bands_count == 0);

    check_plain_blocks_after_insert(&editor, cpos, isize,
      get_validated_colour);

    for (int u = 0; u < NUndoRedo; ++u)
    {
      bands_count = select_count = 0;

      assert(editor_can_undo(&editor));
      assert(editor_undo(&editor));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, cpos, NColourBands);

      assert(select_count == 1);
      check_redraw_select(0, &editor, cpos, cpos + isize, cpos, cpos);

      check_caret(&editor, cpos);
      check_plain_blocks(&editor, -1, 0, -1, 0);

      bands_count = select_count = 0;

      assert(editor_can_redo(&editor));
      assert(editor_redo(&editor, blank_palette));

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, cpos, NColourBands);

      assert(select_count == 1);
      check_redraw_select(0, &editor, cpos, cpos, cpos, cpos + isize);

      check_select(&editor, cpos, cpos + isize);
      check_plain_blocks_after_insert(&editor, cpos, isize,
        get_validated_colour);
    }

    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

void ArrayInsert_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Insert array at caret", test22 },
    { "Replace selection with array", test23 },
    { "Insert array at end", test24 },
    { "Insert array overlapping end", test25 },
    { "Insert zero-length array", test26 },
    { "Replace selection with zero-length array", test27 },
    { "Insert invalid array at caret", test28 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
