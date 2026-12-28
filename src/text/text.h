/*
 * text.h ---- some shared definitions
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

#ifndef __GRX_TEXT_TEXT_H
#define __GRX_TEXT_TEXT_H

#include <glib.h>

#include <fontconfig/fontconfig.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <grx/pixmap.h>
#include <grx/text.h>

/* a glyph that was loaded from a font, followed by the bitmap data */
typedef struct {
    gint left;      /* offset from the cursor to the left edge of the bitmap */
    gint top;       /* offset from the baseline up to the top of the bitmap */
    gint advance_x;
    gint advance_y;
    guint width;
    guint rows;
    gint pitch;     /* bytes per row */
    gboolean is_mono; /* FALSE if there is no 1bpp bitmap to draw */
    guint8 bitmap[];
} GrxGlyph;

struct _GrxFont {
    FT_Face face;
    gchar *data; /* uncompressed file contents or NULL if face reads the file */
    GHashTable *glyphs; /* cache of gunichar -> GrxGlyph */
    GrxGlyph *latin1_glyphs[256]; /* same for the first characters, but faster */
    guint ref_count;
};

struct _GrxTextOptions {
    GrxFont *font;
    GrxColor fg_color;
    GrxColor bg_color;
    GrxTextHAlign h_align;
    GrxTextVAlign v_align;
    guint ref_count;
};

typedef void (*TextDrawBitmapFunc)(int x,int y,int w,int h,int ox, int oy,
                                   unsigned char *bmp,int pitch,int start,
                                   GrxColor fg,GrxColor bg,GrxPixmap *p);

G_GNUC_INTERNAL const GrxGlyph *grx_font_get_glyph(GrxFont *font, gunichar c);
G_GNUC_INTERNAL void grx_font_free_glyphs(GrxFont *font);
G_GNUC_INTERNAL FT_Library grx_get_global_freetype_library(GError **err);
G_GNUC_INTERNAL FcCharSet *script_to_charset(const gchar *script);
G_GNUC_INTERNAL const gchar *get_ft_error_msg(gint code);

#endif /* __GRX_TEXT_TEXT_H */
