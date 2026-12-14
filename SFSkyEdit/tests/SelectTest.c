/*
 *  SFSkyEdit test: Editor selection and redraw tests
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
#include <string.h>
#include <limits.h>

#include "Debug.h"
#include "MacroUtils.h"

#include "EdTestUtil.h"
#include "Tests.h"

enum {
  DefaultPixelColour = 0,
  DefaultStarsHeight = 0,
  DefaultRenderOffset = 0,
  NumColours = 256,
  SelectStart = 15,
  SelectEnd = 3,
  BufferOverrun = 2,
  InsertPos = 9,
  Marker = 0x3d,
};

static void test1(void)
{
  /* Initialise session */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Sky *const sky = edit_sky_get_sky(&edit_sky);
  for (int i = 0; i < NColourBands; ++i)
  {
    assert(sky_get_colour(sky, i) == DefaultPixelColour);
    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == DefaultStarsHeight);
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == DefaultRenderOffset);
  }

  edit_sky_destroy(&edit_sky);
}

static void test2(void)
{
  /* Initialise editors */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky, NULL);
  editor_init(&editor2, &edit_sky, NULL);

  assert(edit_sky_get_sky(&edit_sky) == editor_get_sky(&editor));
  assert(editor_get_sky(&editor) == editor_get_sky(&editor2));

  assert(!editor_can_undo(&editor));
  assert(!editor_can_redo(&editor));

  assert(!editor_undo(&editor));
  assert(!editor_redo(&editor, (PaletteEntry [NumColours]){0}));

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test3a(void)
{
  /* Set caret position */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky, redraw_select_cb);
  editor_init(&editor2, &edit_sky, redraw_select_cb);

  check_caret(&editor, 0);
  check_caret(&editor2, 0);

  select_count = bands_count = 0;

  assert(editor_set_caret_pos(&editor, SelectStart));
  assert(!editor_has_selection(&editor));
  assert(!editor_can_undo(&editor));

  assert(select_count == 1);
  check_redraw_select(0, &editor, 0, 0, SelectStart, SelectStart);

  check_caret(&editor, SelectStart);
  check_caret(&editor2, 0);

  assert(!editor_set_caret_pos(&editor, SelectStart));
  assert(select_count == 1);

  assert(editor_set_caret_pos(&editor, SelectEnd));
  assert(!editor_has_selection(&editor));

  assert(select_count == 2);
  check_redraw_select(1, &editor, SelectStart, SelectStart, SelectEnd, SelectEnd);

  check_caret(&editor, SelectEnd);
  check_caret(&editor2, 0);

  assert(editor_set_caret_pos(&editor2, SelectStart));
  assert(!editor_has_selection(&editor2));

  assert(select_count == 3);
  check_redraw_select(2, &editor2, 0, 0, SelectStart, SelectStart);

  check_caret(&editor, SelectEnd);
  check_caret(&editor2, SelectStart);

  assert(editor_set_caret_pos(&editor, INT_MAX));

  assert(select_count == 4);
  check_redraw_select(3, &editor, SelectEnd, SelectEnd, NColourBands, NColourBands);

  check_caret(&editor, NColourBands);
  check_caret(&editor2, SelectStart);

  assert(editor_set_caret_pos(&editor, INT_MIN));

  assert(bands_count == 0);

  assert(select_count == 5);
  check_redraw_select(4, &editor, NColourBands, NColourBands, 0, 0);

  check_caret(&editor, 0);
  check_caret(&editor2, SelectStart);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test3b(void)
{
  /* Make selection */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  editor_init(&editor2, &edit_sky,
    redraw_select_cb);

  assert(!editor_has_selection(&editor));
  assert(!editor_has_selection(&editor2));

  assert(editor_set_caret_pos(&editor, SelectStart));

  select_count = bands_count = 0;

  assert(!editor_set_selection_end(&editor, SelectStart));
  assert(!editor_has_selection(&editor));

  assert(select_count == 0);

  assert(editor_set_selection_end(&editor, SelectEnd));
  assert(!editor_can_undo(&editor));
  assert(editor_has_selection(&editor));
  assert(!editor_has_selection(&editor2));

  assert(select_count == 1);
  check_redraw_select(0, &editor, SelectStart, SelectStart, SelectStart, SelectEnd);

  check_select(&editor, SelectStart, SelectEnd);
  assert(editor_get_caret_pos(&editor) == SelectStart);
  check_caret(&editor2, 0);

  assert(!editor_set_selection_end(&editor, SelectEnd));
  assert(select_count == 1);

  assert(editor_set_caret_pos(&editor, SelectStart));
  assert(!editor_has_selection(&editor));
  assert(!editor_has_selection(&editor2));

  assert(select_count == 2);
  check_redraw_select(1, &editor, SelectStart, SelectEnd, SelectStart, SelectStart);

  check_caret(&editor, SelectStart);
  check_caret(&editor2, 0);

  assert(editor_set_selection_end(&editor2, SelectEnd));
  assert(!editor_has_selection(&editor));
  assert(editor_has_selection(&editor2));

  assert(select_count == 3);
  check_redraw_select(2, &editor2, 0, 0, 0, SelectEnd);

  check_caret(&editor, SelectStart);
  check_select(&editor2, 0, SelectEnd);

  assert(editor_set_selection_end(&editor, INT_MAX));
  assert(editor_has_selection(&editor));
  assert(editor_has_selection(&editor2));

  assert(select_count == 4);
  check_redraw_select(3, &editor, SelectStart, SelectStart, SelectStart, NColourBands);

  check_select(&editor, SelectStart, NColourBands);
  check_select(&editor2, 0, SelectEnd);

  assert(!editor_set_selection_end(&editor, INT_MAX));
  assert(select_count == 4);

  assert(editor_set_selection_end(&editor, INT_MIN));
  assert(editor_has_selection(&editor));
  assert(editor_has_selection(&editor2));

  assert(select_count == 5);
  check_redraw_select(4, &editor, SelectStart, NColourBands, 0, SelectStart);

  check_select(&editor, 0, SelectStart);
  check_select(&editor2, 0, SelectEnd);

  assert(!editor_set_selection_end(&editor, INT_MIN));
  assert(select_count == 5);
  assert(bands_count == 0);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test4(void)
{
  /* Redraw caret (no callback) */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky, NULL);

  editor_set_caret_pos(&editor, InsertPos);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test5(void)
{
  /* Redraw caret */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  editor_init(&editor2, &edit_sky,
    redraw_select_cb);

  editor_set_caret_pos(&editor, InsertPos);

  assert(select_count == 1);
  assert(bands_count == 0);
  check_redraw_select(0, &editor, 0, 0, InsertPos, InsertPos);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test6(void)
{
  /* Redraw selection (no callback) */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky, NULL);

  assert(editor_set_selection_end(&editor, SelectEnd));

  editor_destroy(&editor);
}

static void test7(void)
{
  /* Redraw selection */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  editor_init(&editor2, &edit_sky,
    redraw_select_cb);

  assert(editor_set_selection_end(&editor, SelectEnd));

  assert(bands_count == 0);
  assert(select_count == 1);
  check_redraw_select(0, &editor, 0, 0, 0, SelectEnd);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test8(void)
{
  /* Redraw colours (no callback) */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky, NULL);
  assert(editor_set_selection_end(&editor, SelectEnd));
  assert(editor_set_plain(&editor, Colour) == EditResult_Changed);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test9(void)
{
  /* Redraw colours */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky, redraw_select_cb);
  editor_init(&editor2, &edit_sky, redraw_select_cb);

  assert(editor_set_selection_end(&editor, SelectEnd));

  assert(select_count == 1);
  check_redraw_select(0, &editor, 0, 0, 0, SelectEnd);
  assert(bands_count == 0);

  assert(editor_set_plain(&editor, Colour) == EditResult_Changed);

  assert(select_count == 1);
  assert(bands_count == 1);
  check_redraw_bands(0, &edit_sky, 0, SelectEnd);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test10(void)
{
  /* Get selected colours */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  assert(editor_set_caret_pos(&editor, SelectStart));
  assert(editor_set_selection_end(&editor, SelectEnd));

  SkyColour dst[NColourBands];
  int ncols = abs(SelectEnd - SelectStart);
  assert(editor_get_array(&editor, dst, ARRAY_SIZE(dst)) == ncols);
  assert(!editor_can_undo(&editor));

  assert(editor_set_plain(&editor, Colour) == EditResult_Changed);

  for (size_t n = 0; n < ARRAY_SIZE(dst); ++n)
  {
    dst[n] = Marker;
  }

  select_count = bands_count = 0;

  assert(editor_get_array(&editor, dst, ARRAY_SIZE(dst)) == ncols);

  assert(bands_count == 0);
  assert(select_count == 0);

  for (int n = 0; n < ncols; ++n)
  {
    DEBUGF("%d: %d\n", n, dst[n]);
    assert(dst[n] == Colour);
    dst[n] = Marker;
  }

  for (size_t n = ncols; n < ARRAY_SIZE(dst); ++n)
  {
    DEBUGF("%zu: %d\n", n, dst[n]);
    assert(dst[n] == Marker);
  }

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test11(void)
{
  /* Select all */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  editor_init(&editor2, &edit_sky,
    redraw_select_cb);

  select_count = bands_count = 0;

  assert(editor_select_all(&editor));
  assert(!editor_can_undo(&editor));

  assert(select_count == 1);
  assert(bands_count == 0);
  check_redraw_select(0, &editor, 0, 0, 0, NColourBands);

  assert(!editor_select_all(&editor));

  assert(editor_has_selection(&editor));
  assert(!editor_has_selection(&editor2));

  check_select(&editor, 0, NColourBands);
  check_caret(&editor2, 0);

  assert(editor_get_caret_pos(&editor) == 0);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test12(void)
{
  /* Clear selection */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor, editor2;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  editor_init(&editor2, &edit_sky,
    redraw_select_cb);

  assert(editor_set_caret_pos(&editor, SelectStart));
  assert(editor_set_caret_pos(&editor2, SelectStart));

  assert(editor_set_selection_end(&editor, SelectEnd));
  assert(editor_set_selection_end(&editor2, SelectEnd));

  select_count = bands_count = 0;

  assert(editor_clear_selection(&editor));
  assert(!editor_can_undo(&editor));

  assert(select_count == 1);
  check_redraw_select(0, &editor, SelectStart, SelectEnd, SelectStart, SelectStart);

  assert(!editor_clear_selection(&editor));
  assert(select_count == 1);
  assert(bands_count == 0);

  assert(!editor_has_selection(&editor));
  assert(editor_has_selection(&editor2));

  check_caret(&editor, SelectStart);
  check_select(&editor2, SelectStart, SelectEnd);
  assert(editor_get_caret_pos(&editor2) == SelectStart);

  editor_destroy(&editor);
  editor_destroy(&editor2);
  edit_sky_destroy(&edit_sky);
}

static void test13(void)
{
  /* Set selection nearest */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  assert(editor_set_caret_pos(&editor, SelectStart));
  assert(editor_set_selection_end(&editor, SelectEnd));

  assert(!editor_set_selection_nearest(&editor, SelectEnd));
  assert(editor_get_caret_pos(&editor) == SelectStart);
  check_select(&editor, SelectStart, SelectEnd);

  assert(editor_set_selection_nearest(&editor, SelectStart));
  assert(!editor_can_undo(&editor));
  assert(editor_get_caret_pos(&editor) == SelectEnd);
  check_select(&editor, SelectStart, SelectEnd);

  int const dist = (abs(SelectStart - SelectEnd) / 2) - 1;
  int old_end = 0, new_end = 0;

  for (new_end = SelectStart - dist;
       new_end <= SelectStart + dist;
       new_end++)
  {
    if (new_end < 0) continue;
    assert(editor_set_selection_nearest(&editor, new_end));
    assert(editor_get_caret_pos(&editor) == SelectEnd);
    check_select(&editor, SelectEnd, new_end);
    old_end = new_end;
  }

  for (new_end = SelectEnd - dist;
       new_end <= SelectEnd + dist;
       new_end++)
  {
    if (new_end < 0) continue;
    assert(editor_set_selection_nearest(&editor, new_end));
    assert(editor_get_caret_pos(&editor) == old_end);
    check_select(&editor, old_end, new_end);
  }

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test44(void)
{
  /* Get no selected colours  */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  SkyColour dst[NColourBands];

  for (size_t n = 0; n < ARRAY_SIZE(dst); ++n)
  {
    dst[n] = Marker;
  }

  assert(editor_get_array(&editor, dst, ARRAY_SIZE(dst)) == 0);

  assert(bands_count == 0);
  assert(select_count == 0);

  for (size_t n = 0; n < ARRAY_SIZE(dst); ++n)
  {
    DEBUGF("%zu: %d\n", n, dst[n]);
    assert(dst[n] == Marker);
  }

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test45(void)
{
  /* Get too many selected colours */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky,
    redraw_select_cb);

  assert(editor_set_caret_pos(&editor, SelectStart));
  assert(editor_set_selection_end(&editor, SelectEnd));
  assert(editor_set_plain(&editor, Colour) == EditResult_Changed);

  SkyColour dst[NColourBands];

  for (size_t n = 0; n < ARRAY_SIZE(dst); ++n)
  {
    dst[n] = Marker;
  }

  int ncols = abs(SelectEnd - SelectStart);
  assert(editor_get_array(&editor, dst, ncols - BufferOverrun) == ncols);

  for (int n = 0; n < ncols - BufferOverrun; ++n)
  {
    DEBUGF("%d: %d\n", n, dst[n]);
    assert(dst[n] == Colour);
    dst[n] = Marker;
  }

  for (size_t n = ncols - BufferOverrun; n < ARRAY_SIZE(dst); ++n)
  {
    DEBUGF("%zu: %d\n", n, dst[n]);
    assert(dst[n] == Marker);
  }

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test46(void)
{
  /* Get selected colour */
  for (int n = 0; n < NBlocks; ++n)
  {
    EditSky edit_sky;
    edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

    Editor editor;
    editor_init(&editor, &edit_sky,
      redraw_select_cb);

    set_plain_blocks(&edit_sky, &editor);

    int const cpos = (n * BlockSize) + (BlockSize - 1);
    int const send = cpos + 2;

    for (int m = 0; m < 2; ++m)
    {
      editor_set_caret_pos(&editor, m ? cpos : send);
      editor_set_selection_end(&editor, m ? send : cpos);

      select_count = bands_count = 0;

      assert(editor_get_selected_colour(&editor) == n * BlockColourGap);

      assert(bands_count == 0);
      assert(select_count == 0);
    }
    editor_destroy(&editor);
    edit_sky_destroy(&edit_sky);
  }
}

void EditorSelection_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Initialise session", test1 },
    { "Initialise editors", test2 },
    { "Set caret position", test3a },
    { "Make selection", test3b },
    { "Redraw caret (no callback)", test4 },
    { "Redraw caret", test5 },
    { "Redraw selection (no callback)", test6 },
    { "Redraw selection", test7 },
    { "Redraw colours (no callback)", test8 },
    { "Redraw colours", test9 },
    { "Get selected colours", test10 },
    { "Get no selected colours", test44 },
    { "Get too many selected colours", test45 },
    { "Get selected colour", test46 },
    { "Select all", test11 },
    { "Clear selection", test12 },
    { "Set selection nearest", test13 },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
