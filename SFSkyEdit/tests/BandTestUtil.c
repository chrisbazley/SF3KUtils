/*
 *  SFSkyEdit test: Shared colour band test utilities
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

#include "Debug.h"
#include "MacroUtils.h"

#include "BandTestUtil.h"

void check_one_block(Editor *const editor, int const cpos,
  int const isize, SkyColour (* const getter)(int))
{
  SkyColour dst[NColourBands];
  get_all(editor, &dst);

  for (int i = cpos; i < cpos + isize && i < NColourBands; ++i)
  {
    DEBUGF("%d: %d\n", i, dst[i]);
    assert(dst[i] == getter(i - cpos));
  }
}

void check_plain_blocks_after_replace(Editor *const editor,
  int const ins, int const dsize, int const isize, SkyColour (* const getter)(int))
{
  check_one_block(editor, ins, isize, getter);
  check_plain_blocks(editor, ins, dsize, ins, isize);
}

void pal_init(PaletteEntry (*const pal)[NumColours])
{
  for (int c = 0; c < NumColours; ++c)
  {
    (*pal)[c] = make_palette_entry(
      c, (3 + c) % NumColours, NumColours - 1 - c);
  }
}

SkyColour get_plain_colour(int const n)
{
  NOT_USED(n);
  return Colour;
}
