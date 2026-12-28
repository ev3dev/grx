/*
 * rblit_14.c ---- ram to ram blit support functions for 1bpp and
 *                 4x1bpp RAM frame drivers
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

#include <glib.h>

#include "colors.h"
#include "libgrx.h"
#include "grdriver.h"
#include "allocate.h"
#include "arith.h"
#include "mempeek.h"
#include "memcopy.h"
#include "memfill.h"

#include "rblit_14.h"

/* frame offset address calculation */
#define FOFS(x,y,lo)  umuladd32((y),(lo),((x)>>3))

#define maskoper(d,op,s,msk) do {                         \
    unsigned char _c_ = peek_b(d);                        \
    poke_b((d), (_c_ & ~(msk)) | ((_c_ op (s)) & (msk))); \
  } while (0)
#define maskset(d,c,msk) \
    poke_b((d),(peek_b(d) & ~(msk)) | ((c) & (msk)))

static unsigned char *LineBuff = NULL;

static int do_alloc(int width) {
    size_t bytes;
    GRX_ENTER();
    bytes = sizeof(char) * (((width+7) >> 3)+2);
    LineBuff = _GrTempBufferAlloc(bytes);
    GRX_RETURN(LineBuff != NULL);
}


static void get_scanline(unsigned char *dptr, unsigned char *sptr, int w) {
    GRX_ENTER();
    fwdcopy_set(sptr,dptr,sptr,w);
    GRX_LEAVE();
}

static void put_scanline(unsigned char *dptr,unsigned char *sptr,int w,
                         GR_int8u lm, GR_int8u rm, int op    ) {
  GRX_ENTER();
  if (w==1) lm &= rm;
  if ( ((GR_int8u)(~lm)) ) {
    switch (op) {
      case C_XOR: maskoper(dptr,^,*sptr,lm); break;
      case C_OR : maskoper(dptr,|,*sptr,lm); break;
      case C_AND: maskoper(dptr,&,*sptr,lm); break;
      default   : maskset(dptr,*sptr,lm);    break;
    }
    if (--w == 0) goto done;
    ++dptr;
    ++sptr;
  }
  if ( ((GR_int8u)(~rm)) ) --w;
  if (w) switch (op) {
      case C_XOR: fwdcopy_xor(dptr,dptr,sptr,w); break;
      case C_OR : fwdcopy_or( dptr,dptr,sptr,w); break;
      case C_AND: fwdcopy_and(dptr,dptr,sptr,w); break;
      default   : fwdcopy_set(dptr,dptr,sptr,w); break;
  }
  if ( ((GR_int8u)(~rm)) )
    switch (op) {
      case C_XOR: maskoper(dptr,^,*sptr,rm); break;
      case C_OR : maskoper(dptr,|,*sptr,rm); break;
      case C_AND: maskoper(dptr,&,*sptr,rm); break;
      default   : maskset(dptr,*sptr,rm);    break;
    }
done:
  GRX_LEAVE();
}

static void invert_scanline(unsigned char *sptr,int w)
{
  GRX_ENTER();
  while (w--)
    sptr[w] = ~sptr[w];
  GRX_LEAVE();
}

G_GNUC_INTERNAL extern void _GR_shift_scanline(GR_int8u **dst,
                                               GR_int8u **src,
                                               int ws, int shift, int planes );

/* Same as _GR_shift_scanline() for one plane, but the leftmost pixel is the
** lowest bit of a byte. */
static void shift_scanline_lsb(unsigned char *dptr, const unsigned char *sptr,
                               int ws, int shift)
{
  int i;
  GRX_ENTER();
  if (shift <= 0) {
    unsigned int prev = 0;
    shift = -shift;
    for (i = 0; i < ws; ++i) {
      unsigned int cur = sptr[i];
      dptr[i] = (cur << shift) | (prev >> (8 - shift));
      prev = cur;
    }
    dptr[ws] = prev >> (8 - shift);
  } else {
    for (i = 0; i < ws - 1; ++i)
      dptr[i] = (sptr[i] >> shift) | (sptr[i + 1] << (8 - shift));
    dptr[i] = sptr[i] >> shift;
  }
  GRX_LEAVE();
}

static void shift_scanline(unsigned char *dptr, unsigned char *sptr,
                           int ws, int shift, int msb_left)
{
  if (msb_left)
    _GR_shift_scanline(&dptr, &sptr, ws, shift, 1);
  else
    shift_scanline_lsb(dptr, sptr, ws, shift);
}


void _GR_rblit_14(GrxFrame *dst,int dx,int dy,
                  GrxFrame *src,int x,int y,int w,int h,
                  GrxColor op, int planes, _GR_blitFunc bitblt, int invert)
{
    int pl;
    GRX_ENTER();
    if(grx_color_get_mode(op) != GRX_COLOR_MODE_IMAGE && do_alloc(w)) {
      GR_int32u doffs, soffs;
      int oper    = C_OPER(op);
      int shift   = ((int)(x&7)) - ((int)(dx&7));
      /* The leftmost pixel is the highest bit in planar modes and the lowest
      ** bit in 1bpp modes. */
      int msb_left = planes > 1;
      GR_int8u lm = msb_left ? 0xff >> (dx & 7) : 0xff << (dx & 7);
      GR_int8u rm = msb_left ? 0xff << ((-(w + dx)) & 7)
                             : 0xff >> ((-(w + dx)) & 7);
      int ws      = ((x+w+7) >> 3) - (x >> 3);
      int wd      = ((dx+w+7) >> 3) - (dx >> 3);
      int dskip   = dst->line_offset;
      int sskip   = src->line_offset;
      if ((dy>y) && (dst->base_address.plane0==src->base_address.plane0)) {
        /* reverse */
        dy += h-1;
        y  += h-1;
        doffs = FOFS(dx,dy,dskip);
        soffs = FOFS( x, y,sskip);
        for (pl=0; pl < planes; ++pl) {
          unsigned char *dptr = &GRX_FRAME_MEMORY_PLANE(&dst->base_address,pl)[doffs];
          unsigned char *sptr = &GRX_FRAME_MEMORY_PLANE(&src->base_address,pl)[soffs];
          int hh = h;
          if (shift) {
            while (hh-- > 0) {
              shift_scanline(LineBuff,sptr,ws,shift,msb_left);
        if (invert)
                invert_scanline(LineBuff,wd);
              put_scanline(dptr,LineBuff,wd,lm,rm,oper);
              dptr -= dskip;
              sptr -= sskip;
            }
          } else {
            while (hh-- > 0) {
              get_scanline(LineBuff, sptr, ws);
              if (invert)
                invert_scanline(LineBuff,wd);
              put_scanline(dptr,LineBuff,wd,lm,rm,oper);
              dptr -= dskip;
              sptr -= sskip;
            }
          }
        }
      } else {
        /* forward */
        doffs = FOFS(dx,dy,dst->line_offset);
        soffs = FOFS( x, y,src->line_offset);
        for (pl=0; pl < planes; ++pl) {
          unsigned char *dptr = &GRX_FRAME_MEMORY_PLANE(&dst->base_address,pl)[doffs];
          unsigned char *sptr = &GRX_FRAME_MEMORY_PLANE(&src->base_address,pl)[soffs];
          int hh = h;
          if (shift) {
            while (hh-- > 0) {
              shift_scanline(LineBuff,sptr,ws,shift,msb_left);
              if (invert)
                invert_scanline(LineBuff,wd);
              put_scanline(dptr,LineBuff,wd,lm,rm,oper);
              dptr += dskip;
              sptr += sskip;
            }
           } else {
             while (hh-- > 0) {
               get_scanline(LineBuff, sptr, ws);
               if (invert)
                 invert_scanline(LineBuff,wd);
               put_scanline(dptr,LineBuff,wd,lm,rm,oper);
               dptr += dskip;
               sptr += sskip;
             }
           }
        }
      }
    } else
      bitblt(dst,dx,dy,src,x,y,w,h,op);
    GRX_LEAVE();
}
