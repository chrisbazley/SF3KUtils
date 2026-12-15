/*
 * SFToSpr: graphics file header readers shared with CSV export
 * Copyright (C) 2026 Christopher Bazley
 */

#ifndef SFgfxread_h
#define SFgfxread_h

#include "SFgfxconv.h"

SFError sfgfx_read_tiles_hdr(MapTilesHeader *hdr, Reader *reader);
SFError sfgfx_read_planets_hdr(PlanetsHeader *hdr, Reader *reader);
SFError sfgfx_read_sky_hdr(SkyHeader *hdr, Reader *reader);

#endif /* SFgfxread_h */
