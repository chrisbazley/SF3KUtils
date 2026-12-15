/*
 *  SFSkyEdit test: Deleting colour bands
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
#include "PalEntry.h"

/* Local headers */
#include "EdTestUtil.h"
#include "Tests.h"

enum {
  NumColours = 256,
  InsertPos = 9,
  FortifyAllocationLimit = 2048,
  NUndoRedo = 2,
};

enum {
  Editor_Destination,
  Editor_High,
  Editor_Middle,
  Editor_Low,
  Editor_Count
};

static const PaletteEntry blank_palette[NumColours] = {0};

static void test20(void)
{
  /* Delete at caret */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  set_plain_blocks(&edit_sky, &editor);
  editor_set_caret_pos(&editor, InsertPos);

  select_count = bands_count = 0;

  assert(editor_delete_colours(&editor) == EditResult_Unchanged);

  check_nop(&editor, blank_palette, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test21(void)
{
  /* Delete selection */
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

  int const del = NBlocks / 2;
  int const cpos = del * BlockSize;
  int const send = (del + 1) * BlockSize;
  editor_set_caret_pos(&editors[Editor_Destination], cpos);
  editor_set_selection_end(&editors[Editor_Destination], send);

  editor_set_caret_pos(&editors[Editor_High], send);
  editor_set_selection_end(&editors[Editor_High], send + BlockSize);

  int const cpos2 = (cpos + send) / 2;
  int const send2 = cpos2 + BlockSize;
  editor_set_caret_pos(&editors[Editor_Middle], cpos2);
  editor_set_selection_end(&editors[Editor_Middle], send2);

  editor_set_caret_pos(&editors[Editor_Low], cpos - BlockSize);
  editor_set_selection_end(&editors[Editor_Low], cpos);

  select_count = bands_count = 0;

  unsigned long limit;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    EditResult const r = editor_delete_colours(&editors[Editor_Destination]);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    if (r != EditResult_NoMem)
    {
      assert(r == EditResult_Changed);
      break;
    }

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(&editors[Editor_Destination], -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);

  assert(bands_count == 1);
  check_redraw_bands(0, &edit_sky, cpos, NColourBands);

  assert(select_count == 3);
  check_redraw_select(select_count-1, &editors[Editor_Destination], cpos, send, cpos, cpos);

  check_caret(&editors[Editor_Destination], cpos);
  check_select(&editors[Editor_High], cpos, cpos + BlockSize);
  check_select(&editors[Editor_Middle], cpos, cpos + (send2 - send));
  check_select(&editors[Editor_Low], cpos - BlockSize, cpos);

  check_plain_blocks(&editors[Editor_Destination], cpos, BlockSize, -1, 0);

  bands_count = select_count = 0;

  assert(editor_delete_colours(&editors[Editor_Destination]) == EditResult_Unchanged);

  check_plain_blocks(&editors[Editor_Destination], cpos, BlockSize, cpos, 0);
  check_caret(&editors[Editor_Destination], cpos);

  assert(editor_can_undo(&editors[Editor_Destination]));
  assert(!editor_undo(&editors[Editor_Destination]));

  check_plain_blocks(&editors[Editor_Destination], cpos, BlockSize, cpos, 0);
  check_caret(&editors[Editor_Destination], cpos);

  assert(editor_can_redo(&editors[Editor_Destination]));
  assert(!editor_redo(&editors[Editor_Destination], blank_palette));

  check_plain_blocks(&editors[Editor_Destination], cpos, BlockSize, cpos, 0);
  check_caret(&editors[Editor_Destination], cpos);

  assert(!editor_undo(&editors[Editor_Destination]));

  assert(select_count == 0);
  assert(bands_count == 0);

  for (int u = 0; u < NUndoRedo; ++u)
  {
    bands_count = select_count = 0;

    assert(editor_can_undo(&editors[Editor_Destination]));
    assert(editor_undo(&editors[Editor_Destination]));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count >= 3);
    assert(select_count <= 6);
    check_redraw_select(select_count-1, &editors[Editor_Destination], cpos, cpos, cpos, send);

    check_select(&editors[Editor_Destination], cpos, send);
    check_select(&editors[Editor_High], send, send + BlockSize);
    check_select(&editors[Editor_Middle], send, send2);
    check_select(&editors[Editor_Low], cpos - BlockSize, send);

    check_plain_blocks(&editors[Editor_Destination], -1, 0, -1, 0);

    bands_count = select_count = 0;

    assert(editor_can_redo(&editors[Editor_Destination]));
    assert(editor_redo(&editors[Editor_Destination], blank_palette));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, cpos, NColourBands);

    assert(select_count == 4);
    check_redraw_select(select_count-1, &editors[Editor_Destination], cpos, send, cpos, cpos);

    check_caret(&editors[Editor_Destination], cpos);
    check_select(&editors[Editor_High], cpos, cpos + BlockSize);
    check_select(&editors[Editor_Middle], cpos, cpos2);
    check_select(&editors[Editor_Low], cpos - BlockSize, cpos);

    check_plain_blocks(&editors[Editor_Destination], cpos, BlockSize, -1, 0);
  }

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

void Delete_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Delete at caret", test20 },
    { "Delete selection", test21 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
