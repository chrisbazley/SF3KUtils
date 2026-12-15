/*
 *  SFSkyEdit test: Copying and moving colour bands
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

enum {
  SelectStart = 15,
  SelectEnd = 3,
};

enum {
  Copy_Destination,
  Copy_Source,
  Copy_Count
};

static void check_plain_blocks_after_move(Editor *const editor,
  int const ins, int const del, int const isize, SkyColour (* const getter)(int))
{
  check_one_block(editor, del < ins ? ins - isize : ins, isize, getter);
  check_plain_blocks(editor, del, isize, ins, isize);
}

static SkyColour get_copied(int const n)
{
  int const src = (NBlocks * BlockSize) / 2 + n;
  return int_to_colour((src / BlockSize) * BlockColourGap);
}

static SkyColour get_copied_up(int const n)
{
  int const src = ((NBlocks * BlockSize) / 4) + n;
  return int_to_colour((src / BlockSize) * BlockColourGap);
}

static SkyColour get_moved_to_end(int const n)
{
  NOT_USED(n);
  return int_to_colour((NBlocks / 2) * BlockColourGap);
}

static EditResult copy(Editor *const dst, Editor *const src)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_copy(dst, src);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(dst, -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);

  return r;
}

static void test61(void)
{
  /* Copy zero-length */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editors[Copy_Count];
  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_init(&editors[i], &edit_sky,
      redraw_select_cb);
  }

  set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

  editor_set_caret_pos(&editors[Copy_Destination], InsertPos);
  editor_set_caret_pos(&editors[Copy_Source], SelectStart);

  assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Unchanged);

  check_nop(&editors[Copy_Destination], blank_palette, InsertPos);

  check_caret(&editors[Copy_Source], SelectStart);
  check_plain_blocks(&editors[Copy_Source], -1, 0, -1, 0);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

static void test62(void)
{
  /* Copy invalid insert pos */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editors[Copy_Count];
  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_init(&editors[i], &edit_sky,
      redraw_select_cb);
  }

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_set_caret_pos(&editors[i], SelectStart);
    editor_set_selection_end(&editors[i], SelectEnd);
  }

  assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Unchanged);

  assert(!editor_can_undo(&editors[Copy_Destination]));
  assert(!editor_can_undo(&editors[Copy_Source]));

  set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_set_caret_pos(&editors[i], SelectStart);
    editor_set_selection_end(&editors[i], SelectEnd);
  }

  assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Unchanged);

  assert(bands_count == 0);
  assert(select_count == 0);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    check_select(&editors[i], SelectStart, SelectEnd);
    check_plain_blocks(&editors[i], -1, 0, -1, 0);
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

static void test63(void)
{
  /* Copy to end */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editors[Copy_Count];
  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_init(&editors[i], &edit_sky,
      redraw_select_cb);
  }

  set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

  editor_set_caret_pos(&editors[Copy_Source], SelectStart);
  editor_set_selection_end(&editors[Copy_Source], SelectEnd);
  editor_set_caret_pos(&editors[Copy_Destination], NColourBands);

  assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Unchanged);

  check_nop(&editors[Copy_Destination], blank_palette, NColourBands);
  check_select(&editors[Copy_Source], SelectStart, SelectEnd);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

static void test64(void)
{
  /* Copy overlapping end */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editors[Copy_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

    int const start = (NBlocks * BlockSize) / 2;
    editor_set_caret_pos(&editors[Copy_Source], start + isize);
    editor_set_selection_end(&editors[Copy_Source], start);

    int const ipos = NColourBands - 1;
    editor_set_caret_pos(&editors[Copy_Destination], ipos);

    assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

    assert(editor_can_undo(&editors[Copy_Destination]));
    assert(editor_can_undo(&editors[Copy_Source]));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, ipos, NColourBands);

    assert(select_count == 1);
    check_redraw_select(0, &editors[Copy_Destination], ipos, ipos, ipos, NColourBands);

    check_select(&editors[Copy_Source], start + isize, start);
    check_select(&editors[Copy_Destination], ipos, NColourBands);

    check_plain_blocks_after_insert(&editors[Copy_Destination], ipos, isize, get_copied);

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static void check_copy_down(EditSky *const edit_sky, Editor *const editors,
  int const start, int const ipos, int const isize, SkyColour (* const getter)(int))
{
  assert(editor_can_undo(&editors[Copy_Destination]));
  assert(editor_can_undo(&editors[Copy_Source]));

  assert(bands_count == 1);
  check_redraw_bands(0, edit_sky, ipos, NColourBands);

  assert(select_count == 2);
  check_redraw_select(0, &editors[Copy_Source], start + isize, start,
    start + (2 * isize), start + isize);

  check_redraw_select(1, &editors[Copy_Destination], ipos, ipos, ipos, ipos + isize);

  check_select(&editors[Copy_Source],
    start + (2 * isize), start + isize);

  check_select(&editors[Copy_Destination], ipos, ipos + isize);

  check_plain_blocks_after_insert(&editors[Copy_Destination],
    ipos, isize, getter);
}

static void test65(void)
{
  /* Copy down */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editors[Copy_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

    int const start = (NBlocks * BlockSize) / 2;
    editor_set_caret_pos(&editors[Copy_Source], start + isize);
    editor_set_selection_end(&editors[Copy_Source], start);

    int const ipos = start - 1;
    editor_set_caret_pos(&editors[Copy_Destination], ipos);

    assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

    check_copy_down(&edit_sky, editors, start, ipos, isize, get_copied);

    for (int u = 0; u < NUndoRedo; ++u)
    {
      bands_count = select_count = 0;

      assert(editor_undo(&editors[Copy_Destination]));

      assert(select_count == 2);
      check_redraw_select(0, &editors[Copy_Source],
        start + (2 * isize), start + isize, start + isize, start);

      check_redraw_select(1, &editors[Copy_Destination],
        ipos, ipos + isize, ipos, ipos);

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, ipos, NColourBands);

      check_select(&editors[Copy_Source], start, start + isize);
      check_caret(&editors[Copy_Destination], ipos);
      check_plain_blocks(&editors[Copy_Destination], -1, 0, -1, 0);

      bands_count = select_count = 0;

      assert(editor_can_redo(&editors[Copy_Source]));
      assert(editor_can_redo(&editors[Copy_Destination]));
      assert(editor_redo(&editors[Copy_Destination], blank_palette));

      check_copy_down(&edit_sky, editors, start, ipos, isize, get_copied);
    }

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static void check_copy_up(EditSky *const edit_sky, Editor *const editors,
  int const start, int const ipos, int const isize, SkyColour (* const getter)(int))
{
  assert(editor_can_undo(&editors[Copy_Destination]));
  assert(editor_can_undo(&editors[Copy_Source]));

  assert(bands_count == 1);
  check_redraw_bands(0, edit_sky, ipos, NColourBands);

  assert(select_count == 1);
  check_redraw_select(0, &editors[Copy_Destination], ipos, ipos, ipos, ipos + isize);

  check_select(&editors[Copy_Source], start + isize, start);
  check_select(&editors[Copy_Destination], ipos, ipos + isize);

  check_plain_blocks_after_insert(&editors[Copy_Destination],
    ipos, isize, getter);
}

static void test66(void)
{
  /* Copy up */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editors[Copy_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

    int const start = (NBlocks * BlockSize) / 4;
    editor_set_caret_pos(&editors[Copy_Source], start + isize);
    editor_set_selection_end(&editors[Copy_Source], start);

    int const ipos = (NBlocks * BlockSize) - MaxInsertLen;
    editor_set_caret_pos(&editors[Copy_Destination], ipos);

    assert(copy(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

    check_copy_up(&edit_sky, editors, start, ipos, isize, get_copied_up);

    for (int u = 0; u < NUndoRedo; ++u)
    {
      bands_count = select_count = 0;
      assert(editor_undo(&editors[Copy_Destination]));

      assert(select_count == 1);
      check_redraw_select(0, &editors[Copy_Destination], ipos, ipos + isize, ipos, ipos);

      assert(bands_count == 1);
      check_redraw_bands(0, &edit_sky, ipos, NColourBands);

      check_caret(&editors[Copy_Destination], ipos);
      check_plain_blocks(&editors[Copy_Destination], -1, 0, -1, 0);

      bands_count = select_count = 0;

      assert(editor_can_redo(&editors[Copy_Source]));
      assert(editor_can_redo(&editors[Copy_Destination]));
      assert(editor_redo(&editors[Copy_Destination], blank_palette));

      check_copy_up(&edit_sky, editors, start, ipos, isize, get_copied_up);
    }

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static EditResult move(Editor *const dst, Editor *const src)
{
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = editor_move(dst, src);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(dst, -1, 0, -1, 0);
  }
  assert(limit != FortifyAllocationLimit);

  return r;
}

static void test67(void)
{
  /* Move zero-length */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editors[Copy_Count];
  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_init(&editors[i], &edit_sky,
      redraw_select_cb);
  }

  set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

  editor_set_caret_pos(&editors[Copy_Destination], InsertPos);
  editor_set_caret_pos(&editors[Copy_Source], SelectStart);

  assert(move(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Unchanged);

  check_nop(&editors[Copy_Destination], blank_palette, InsertPos);
  check_caret(&editors[Copy_Source], SelectStart);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    check_plain_blocks(&editors[i], -1, 0, -1, 0);
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

static void test68(void)
{
  /* Move invalid insert pos */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editors[Copy_Count];
  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_init(&editors[i], &edit_sky,
      redraw_select_cb);
  }

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_set_caret_pos(&editors[i], SelectStart);
    editor_set_selection_end(&editors[i], SelectEnd);
  }

  assert(move(&editors[Copy_Destination], &editors[Copy_Source]) ==
    EditResult_Unchanged);

  assert(!editor_can_undo(&editors[Copy_Destination]));
  assert(!editor_can_undo(&editors[Copy_Source]));

  set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_set_caret_pos(&editors[i], SelectStart);
    editor_set_selection_end(&editors[i], SelectEnd);
  }

  assert(move(&editors[Copy_Destination], &editors[Copy_Source]) ==
    EditResult_Unchanged);

  assert(bands_count == 0);
  assert(select_count == 0);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    check_select(&editors[i], SelectStart, SelectEnd);
    check_plain_blocks(&editors[i], -1, 0, -1, 0);
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

static void check_move_up(EditSky *const edit_sky, Editor *const editors,
  int const start, int const ipos, int const isize, SkyColour (* const getter)(int))
{
  assert(editor_can_undo(&editors[Copy_Destination]));
  assert(editor_can_undo(&editors[Copy_Source]));

  assert(bands_count == 1);
  check_redraw_bands(0, edit_sky, start, ipos);

  assert(select_count == 2);
  check_redraw_select(select_count - 1, &editors[Copy_Destination],
    ipos, ipos, ipos - isize, ipos);

  check_select(&editors[Copy_Destination], ipos - isize, ipos);

  check_plain_blocks_after_move(&editors[Copy_Destination],
      ipos, start, isize, getter);
}

static void check_and_redo_move_up(EditSky *const edit_sky, Editor *const editors,
  int const start, int const ipos, int const isize, SkyColour (* const getter)(int))
{
  check_redraw_select(0, &editors[Copy_Source], start, start + isize, start, start);
  check_caret(&editors[Copy_Source], start);
  check_move_up(edit_sky, editors, start, ipos, isize, getter);

  for (int u = 0; u < NUndoRedo; ++u)
  {
    bands_count = select_count = 0;
    assert(editor_undo(&editors[Copy_Destination]));

    assert(select_count == 2);
    check_redraw_select(select_count-1, &editors[Copy_Destination],
      ipos - isize, ipos, ipos, ipos);

    assert(bands_count == 1);
    check_redraw_bands(0, edit_sky, start, ipos);

    /* Can't restore the source editor's selection because the source editor
       may no longer exist. */
    check_caret(&editors[Copy_Source], start + isize);

    check_caret(&editors[Copy_Destination], ipos);
    check_plain_blocks(&editors[Copy_Destination], -1, 0, -1, 0);

    bands_count = select_count = 0;

    assert(editor_can_redo(&editors[Copy_Source]));
    assert(editor_can_redo(&editors[Copy_Destination]));
    assert(editor_redo(&editors[Copy_Destination], blank_palette));

    check_move_up(edit_sky, editors, start, ipos, isize, getter);
  }
}

static void check_move_down(EditSky *const edit_sky, Editor *const editors,
  int const start, int const ipos, int const isize, SkyColour (* const getter)(int))
{
  assert(editor_can_undo(&editors[Copy_Destination]));
  assert(editor_can_undo(&editors[Copy_Source]));

  assert(bands_count == 1);
  check_redraw_bands(0, edit_sky, start + isize, ipos);

  assert(select_count == 3);
  check_redraw_select(select_count - 1, &editors[Copy_Destination],
    ipos, ipos, ipos, ipos + isize);

  check_select(&editors[Copy_Destination], ipos, ipos + isize);

  check_plain_blocks_after_move(&editors[Copy_Destination],
      ipos, start, isize, getter);
}

static void check_and_redo_move_down(EditSky *const edit_sky, Editor *const editors,
  int const start, int const ipos, int const isize, SkyColour (* const getter)(int))
{
  check_redraw_select(0, &editors[Copy_Source], start, start + isize,
    start, start);
  check_caret(&editors[Copy_Source], start + isize);
  check_move_down(edit_sky, editors, start, ipos, isize, getter);

  for (int u = 0; u < NUndoRedo; ++u)
  {
    bands_count = select_count = 0;
    assert(editor_undo(&editors[Copy_Destination]));

    assert(select_count == 3);
    check_redraw_select(select_count-1, &editors[Copy_Destination], ipos, ipos + isize, ipos, ipos);

    assert(bands_count == 1);
    check_redraw_bands(0, edit_sky, ipos, start + isize);

    /* Can't restore the source editor's selection because the source editor
       may no longer exist. */
    check_caret(&editors[Copy_Source], start + isize);

    check_caret(&editors[Copy_Destination], ipos);
    check_plain_blocks(&editors[Copy_Destination], -1, 0, -1, 0);

    bands_count = select_count = 0;

    assert(editor_can_redo(&editors[Copy_Source]));
    assert(editor_can_redo(&editors[Copy_Destination]));
    assert(editor_redo(&editors[Copy_Destination], blank_palette));

    check_move_down(edit_sky, editors, start, ipos, isize, getter);
  }
}

static void test69(void)
{
  /* Move to end */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editors[Copy_Count];
  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_init(&editors[i], &edit_sky,
      redraw_select_cb);
  }

  set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

  int const del = NBlocks / 2;
  int const cpos = del * BlockSize;
  int const send = (del + 1) * BlockSize;
  editor_set_caret_pos(&editors[Copy_Source], cpos);
  editor_set_selection_end(&editors[Copy_Source], send);

  editor_set_caret_pos(&editors[Copy_Destination], NColourBands);

  assert(move(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

  check_and_redo_move_up(&edit_sky, editors, cpos, NColourBands, send - cpos,
    get_moved_to_end);

  for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
  {
    editor_destroy(&editors[i]);
  }
  edit_sky_destroy(&edit_sky);
}

static void test70(void)
{
  /* Move overlapping end */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editors[Copy_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

    int const start = (NBlocks * BlockSize) / 2;
    editor_set_caret_pos(&editors[Copy_Source], start + isize);
    editor_set_selection_end(&editors[Copy_Source], start);

    int const ipos = NColourBands - 1;
    editor_set_caret_pos(&editors[Copy_Destination], ipos);

    assert(move(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

    assert(editor_can_undo(&editors[Copy_Destination]));
    assert(editor_can_undo(&editors[Copy_Source]));

    assert(bands_count == 1);
    check_redraw_bands(0, &edit_sky, start, ipos);

    assert(select_count == 2);
    check_redraw_select(0, &editors[Copy_Source], start, start + isize, start, start);
    check_redraw_select(1, &editors[Copy_Destination], ipos, ipos, ipos - isize, ipos);

    check_caret(&editors[Copy_Source], start);
    check_select(&editors[Copy_Destination], ipos - isize, ipos);

    check_plain_blocks_after_move(&editors[Copy_Destination],
        ipos, start, isize, get_copied);

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static void test71(void)
{
  /* Move down */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editors[Copy_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

    int const start = (NBlocks * BlockSize) / 2;
    editor_set_caret_pos(&editors[Copy_Source], start + isize);
    editor_set_selection_end(&editors[Copy_Source], start);

    int const ipos = start - 1;
    editor_set_caret_pos(&editors[Copy_Destination], ipos);

    assert(move(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

    check_and_redo_move_down(&edit_sky, editors, start, ipos, isize, get_copied);

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

static void test72(void)
{
  /* Move up */
  for (int isize = 1; isize <= MaxInsertLen; ++isize)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editors[Copy_Count];
    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_init(&editors[i], &edit_sky,
        redraw_select_cb);
    }

    set_plain_blocks(&edit_sky, &editors[Copy_Destination]);

    int const start = (NBlocks * BlockSize) / 4;
    editor_set_caret_pos(&editors[Copy_Source], start + isize);
    editor_set_selection_end(&editors[Copy_Source], start);

    int const ipos = (NBlocks * BlockSize) - MaxInsertLen;
    editor_set_caret_pos(&editors[Copy_Destination], ipos);

    assert(move(&editors[Copy_Destination],
      &editors[Copy_Source]) == EditResult_Changed);

    check_and_redo_move_up(&edit_sky, editors, start, ipos, isize, get_copied_up);

    for (size_t i = 0; i < ARRAY_SIZE(editors); ++i)
    {
      editor_destroy(&editors[i]);
    }
    edit_sky_destroy(&edit_sky);
  }
}

void Transfer_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Copy zero-length", test61 },
    { "Copy invalid insert pos", test62 },
    { "Copy to end", test63 },
    { "Copy overlapping end", test64 },
    { "Copy down", test65 },
    { "Copy up", test66 },
    { "Move zero-length", test67 },
    { "Move invalid insert pos", test68 },
    { "Move to end", test69 },
    { "Move overlapping end", test70 },
    { "Move down", test71 },
    { "Move up", test72 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
