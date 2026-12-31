/*
 *  SFSkyEdit test: Render offset and stars height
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
  DefaultStarsHeight = 0,
  DefaultRenderOffset = 0,
  NumColours = 256,
  RenderOffset = 979,
  StarsHeight = -999,
  FortifyAllocationLimit = 2048,
};

static const PaletteEntry blank_palette[NumColours] = {0};

static void test73(void)
{
  /* Set render offset */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky, redraw_select_cb);
  set_plain_blocks(&edit_sky, &editor);
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = edit_sky_set_render_offset(&edit_sky, RenderOffset);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(&editor, -1, 0, -1, 0);
    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == DefaultStarsHeight);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == DefaultRenderOffset);
  }
  assert(limit != FortifyAllocationLimit);
  assert(r == EditResult_Changed);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  int i = 0;
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, MaxRenderOffset) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, MaxRenderOffset + 1) == EditResult_Unchanged);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, INT_MAX) == EditResult_Unchanged);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, MaxRenderOffset) == EditResult_Unchanged);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, MinRenderOffset) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, MinRenderOffset - 1) == EditResult_Unchanged);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, INT_MIN) == EditResult_Unchanged);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  assert(render_offset_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, MinRenderOffset) == EditResult_Unchanged);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  assert(render_offset_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_undo(&editor));
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
    assert(render_offset_count == i);
  }

  assert(editor_undo(&editor));
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_undo(&editor));
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
    assert(render_offset_count == i);
  }

  assert(editor_undo(&editor));
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  assert(editor_undo(&editor));
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == DefaultRenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  assert(editor_redo(&editor, blank_palette));
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  assert(editor_redo(&editor, blank_palette));
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_redo(&editor, blank_palette));
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
    assert(render_offset_count == i);
  }

  assert(editor_redo(&editor, blank_palette));
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  check_redraw_render_offset(i++, &edit_sky);
  assert(render_offset_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_redo(&editor, blank_palette));
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
    assert(render_offset_count == i);
  }

  assert(select_count == 0);
  assert(bands_count == 0);
  check_plain_blocks(&editor, -1, 0, -1, 0);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test74(void)
{
  /* Set stars height */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky, redraw_select_cb);
  set_plain_blocks(&edit_sky, &editor);
  select_count = bands_count = 0;

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = edit_sky_set_stars_height(&edit_sky, StarsHeight);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(&editor, -1, 0, -1, 0);
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == DefaultRenderOffset);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == DefaultStarsHeight);
  }
  assert(limit != FortifyAllocationLimit);
  assert(r == EditResult_Changed);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
  int i = 0;
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, MaxStarsHeight) == EditResult_Changed);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, MaxStarsHeight + 1) == EditResult_Unchanged);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, INT_MAX) == EditResult_Unchanged);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, MaxStarsHeight) == EditResult_Unchanged);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, MinStarsHeight) == EditResult_Changed);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  /* Keep the no-op edit for the undo checks even if int cannot go lower. */
  int const at_or_below_min = MinStarsHeight - (INT_MIN < MinStarsHeight);
  assert(edit_sky_set_stars_height(&edit_sky, at_or_below_min) == EditResult_Unchanged);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, INT_MIN) == EditResult_Unchanged);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
  assert(stars_height_count == i);

  assert(edit_sky_set_stars_height(&edit_sky, MinStarsHeight) == EditResult_Unchanged);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
  assert(stars_height_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_undo(&editor));
    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
    assert(stars_height_count == i);
  }

  assert(editor_undo(&editor));
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_undo(&editor));
    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
    assert(stars_height_count == i);
  }

  assert(editor_undo(&editor));
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(editor_undo(&editor));
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == DefaultStarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(editor_redo(&editor, blank_palette));
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(editor_redo(&editor, blank_palette));
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_redo(&editor, blank_palette));
    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
    assert(stars_height_count == i);
  }

  assert(editor_redo(&editor, blank_palette));
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  for (int n = 0; n < 3; ++n)
  {
    assert(!editor_redo(&editor, blank_palette));
    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);
    assert(stars_height_count == i);
  }

  assert(select_count == 0);
  assert(bands_count == 0);
  check_plain_blocks(&editor, -1, 0, -1, 0);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test75(void)
{
  /* Add render offset */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb,
    redraw_stars_height_cb);

  Editor editor;
  editor_init(&editor, &edit_sky, redraw_select_cb);
  set_plain_blocks(&edit_sky, &editor);
  select_count = bands_count = 0;

  assert(edit_sky_set_stars_height(&edit_sky, StarsHeight) == EditResult_Changed);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
  int i = 0;
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(edit_sky_set_render_offset(&edit_sky, RenderOffset) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  int j = 0;
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  unsigned long limit;
  EditResult r = EditResult_Unchanged;
  for (limit = 0; limit < FortifyAllocationLimit; ++limit)
  {
    Fortify_SetNumAllocationsLimit(limit);
    r = edit_sky_add_render_offset(&edit_sky, RenderOffset);
    Fortify_SetNumAllocationsLimit(ULONG_MAX);

    assert(select_count == 0);
    assert(bands_count == 0);
    check_plain_blocks(&editor, -1, 0, -1, 0);

    if (r != EditResult_NoMem)
    {
      break;
    }

    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  }
  assert(limit != FortifyAllocationLimit);
  assert(r == EditResult_Changed);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2 * RenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight - RenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(edit_sky_add_render_offset(&edit_sky, 0) == EditResult_Unchanged);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2 * RenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight - RenderOffset);
  assert(stars_height_count == i);

  assert(edit_sky_add_render_offset(&edit_sky, INT_MAX) == EditResult_Changed);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MaxRenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(edit_sky_add_render_offset(&edit_sky, RenderOffset) == EditResult_Unchanged);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MaxRenderOffset);
  assert(stars_height_count == i);

  assert(edit_sky_add_render_offset(&edit_sky, INT_MIN) == EditResult_Changed);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MinRenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(edit_sky_add_render_offset(&edit_sky, 0) == EditResult_Unchanged);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MinRenderOffset);
  assert(stars_height_count == i);

  assert(edit_sky_add_render_offset(&edit_sky, -RenderOffset) == EditResult_Unchanged);

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MinRenderOffset);
  assert(stars_height_count == i);

  for (int n = 0; n < 2; ++n)
  {
    assert(!editor_undo(&editor));

    assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MinRenderOffset);
    assert(render_offset_count == j);

    assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
      StarsHeight + RenderOffset - MinRenderOffset);
    assert(stars_height_count == i);
  }

  assert(editor_undo(&editor));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MaxRenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(!editor_undo(&editor));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MaxRenderOffset);
  assert(stars_height_count == i);

  assert(editor_undo(&editor));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2 * RenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight - RenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(!editor_undo(&editor));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2 * RenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight - RenderOffset);
  assert(stars_height_count == i);

  assert(editor_undo(&editor));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(editor_redo(&editor, blank_palette));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2 * RenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight - RenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(!editor_redo(&editor, blank_palette));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2 * RenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight - RenderOffset);
  assert(stars_height_count == i);

  assert(editor_redo(&editor, blank_palette));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  check_redraw_render_offset(j++, &edit_sky);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MaxRenderOffset);
  check_redraw_stars_height(i++, &edit_sky);
  assert(stars_height_count == i);

  assert(!editor_redo(&editor, blank_palette));

  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == MaxRenderOffset);
  assert(render_offset_count == j);

  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) ==
    StarsHeight + RenderOffset - MaxRenderOffset);
  assert(stars_height_count == i);

  assert(select_count == 0);
  assert(bands_count == 0);
  check_plain_blocks(&editor, -1, 0, -1, 0);

  editor_destroy(&editor);
  edit_sky_destroy(&edit_sky);
}

static void test76(void)
{
  /* Set render offset (no callback) */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, NULL, redraw_stars_height_cb);

  assert(edit_sky_set_render_offset(&edit_sky, RenderOffset) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == RenderOffset);
  assert(render_offset_count == 0);

  edit_sky_destroy(&edit_sky);
}

static void test77(void)
{
  /* Set stars height (no callback) */
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, redraw_bands_cb, redraw_render_offset_cb, NULL);

  assert(edit_sky_set_stars_height(&edit_sky, StarsHeight) == EditResult_Changed);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == StarsHeight);
  assert(stars_height_count == 0);

  edit_sky_destroy(&edit_sky);
}

static void test_render_offset_extreme_stars_height(void)
{
  EditSky edit_sky;
  edit_sky_init(&edit_sky, NULL, NULL, NULL, NULL);

  assert(edit_sky_set_render_offset(&edit_sky, 1) == EditResult_Changed);
  assert(edit_sky_set_stars_height(&edit_sky, MinStarsHeight) == EditResult_Changed);
  assert(edit_sky_add_render_offset(&edit_sky, -1) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 0);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight + 1);

  assert(edit_sky_set_stars_height(&edit_sky, 0) == EditResult_Changed);
  assert(edit_sky_add_render_offset(&edit_sky, 1) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 1);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == -1);

  assert(edit_sky_set_stars_height(&edit_sky, MinStarsHeight) == EditResult_Changed);
  assert(edit_sky_add_render_offset(&edit_sky, 1) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 2);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MinStarsHeight);

  assert(edit_sky_set_stars_height(&edit_sky, MaxStarsHeight) == EditResult_Changed);
  assert(edit_sky_add_render_offset(&edit_sky, -1) == EditResult_Changed);
  assert(sky_get_render_offset(edit_sky_get_sky(&edit_sky)) == 1);
  assert(sky_get_stars_height(edit_sky_get_sky(&edit_sky)) == MaxStarsHeight);
  edit_sky_destroy(&edit_sky);
}

void SkySettings_tests(void)
{
  static const EditorTest unit_tests[] =
  {
    { "Set render offset", test73 },
    { "Set stars height", test74 },
    { "Add render offset", test75 },
    { "Set render offset (no callback)", test76 },
    { "Set stars height (no callback)", test77 },
    { "Add render offset near star height limits", test_render_offset_extreme_stars_height },
  };

  run_editor_tests(unit_tests, ARRAY_SIZE(unit_tests));
}
