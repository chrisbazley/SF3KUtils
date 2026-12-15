/*
 *  SFToSpr - Star Fighter 3000 graphics converter
 *  CSV export
 *  Copyright (C) 2000 Christopher Bazley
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

#include "stdlib.h"

#include "Macros.h"
#include "strb.h"
#include "SFgfxread.h"

SFError tiles_to_csv(Reader *const reader, Writer *const writer)
{
  MapTilesHeader hdr = {0};
  SFError err = sfgfx_read_tiles_hdr(&hdr, reader);
  if (err != SFError_OK)
  {
    return err;
  }

  STRB_DECL_FIXED(line, sizeof("255,255,255,255\n") - 1);
  if (strb_printf(line, "%d,%d,%d,%d\n",
                      hdr.splash_anim_1[0],
                      hdr.splash_anim_1[1],
                      hdr.splash_anim_1[2],
                      hdr.splash_anim_1[3]))
  {
    abort();
  }
  writer_fwrite(strb_cptr(line), strb_len(line), 1, writer);

  if (strb_printf(line, "%d,%d,%d,%d\n",
                  hdr.splash_anim_2[0],
                  hdr.splash_anim_2[1],
                  hdr.splash_anim_2[2],
                  hdr.splash_anim_2[3]))
  {
    abort();
  }
  writer_fwrite(strb_cptr(line), strb_len(line), 1, writer);

  if (strb_printf(line, "%d,%d,%d,%d\n",
                  hdr.splash_2_triggers[0],
                  hdr.splash_2_triggers[1],
                  hdr.splash_2_triggers[2],
                  hdr.splash_2_triggers[3]))
  {
    abort();
  }

  writer_fwrite(strb_cptr(line), strb_len(line), 1, writer);

  return err;
}

/* ----------------------------------------------------------------------- */

SFError planets_to_csv(Reader *const reader, Writer *const writer)
{
  PlanetsHeader hdr = {0};
  SFError err = sfgfx_read_planets_hdr(&hdr, reader);
  if (err != SFError_OK)
  {
    return err;
  }

  for (int32_t planet = 0; planet <= hdr.last_image_num && !writer_ferror(writer); planet++)
  {
    STRB_DECL_FIXED(line, sizeof("-2147483648,-2147483648\n") - 1);
    if (strb_printf(line, "%d,%d\n",
                    hdr.paint_coords[planet].x_offset,
                    hdr.paint_coords[planet].y_offset))
    {
      abort();
    }
    writer_fwrite(strb_cptr(line), strb_len(line), 1, writer);
  }

  return err;
}

/* ----------------------------------------------------------------------- */

SFError sky_to_csv(Reader *const reader, Writer *const writer)
{
  SkyHeader hdr = {0};
  SFError err = sfgfx_read_sky_hdr(&hdr, reader);
  if (err != SFError_OK)
  {
    return err;
  }

  STRB_DECL_FIXED(line, sizeof("-2147483648,-2147483648\n") - 1);
  if (strb_printf(line, "%d,%d\n",
                        hdr.render_offset,
                        hdr.min_stars_height))
  {
    abort();
  }
  writer_fwrite(strb_cptr(line), strb_len(line), 1, writer);

  return err;
}
