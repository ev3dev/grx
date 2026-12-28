/*
 * shiftscl.c ---- shift and copy an array (scanline)
 *                 for 1bpp and 4x1bpp frame driver blit operations
 *
 * Copyright (c) 1998 Hartmut Schirmer
 *
 * This file is part of the GRX graphics library.
 *
 * The GRX graphics library is free software; you can redistribute it
 * and/or modify it under some conditions; see the "copying.grx" file
 * for details.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

#include "libgrx.h"

/* Only reads the ws bytes of each source plane. Pixels that are shifted in from
** outside of them are 0. */
void _GR_shift_scanline(GR_int8u **dst,
                        GR_int8u **src,
                        int ws, int shift, int planes) {
  int plane, i;

  GRX_ENTER();
  for (plane = 0; plane < planes; ++plane) {
    const GR_int8u *s = src[plane];
    GR_int8u *d = dst[plane];
    if (shift <= 0) {
      int rs = -shift;
      unsigned int prev = 0;
      for (i = 0; i < ws; ++i) {
        unsigned int cur = s[i];
        d[i] = ((prev << 8) | cur) >> rs;
        prev = cur;
      }
      d[ws] = (prev << 8) >> rs;
    } else {
      for (i = 0; i < ws - 1; ++i)
        d[i] = (s[i] << shift) | (s[i + 1] >> (8 - shift));
      d[i] = s[i] << shift;
    }
  }
  GRX_LEAVE();
}
