/*
 * drawtext.c - draw a character string
 *
 * Copyright (c) 2017 David Lechner <david@lechnology.com>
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

#include <ft2build.h>
#include FT_FREETYPE_H

#include <grx/context.h>
#include <grx/draw.h>
#include <grx/frame_mode.h>
#include <grx/text.h>

#include <string.h>
#include "libgrx.h"
#include "text.h"

/**
 * grx_draw_text:
 * @text: The text to draw
 * @x: The x coordinate
 * @y: The y coordinate
 * @options: #GrxTextOptions to control how the text is drawn
 *
 * Draws the text at the specified coordinates using @options.
 *
 * The position of the text relative to the coordinates will depend on the
 * alignment given in @options.
 */
void grx_draw_text(const gchar *text, gint x, gint y, GrxTextOptions *options)
{
    const GrxGlyph *glyph;
    GrxContext ctx;
    GrxFrameMemory mem;
    gint x_offset, y_offset;
    gunichar c;

    g_return_if_fail(text != NULL);
    g_return_if_fail(options != NULL);
    g_return_if_fail(options->font != NULL);

    // FIXME: we are iterating the text multiple times here
    switch (options->h_align) {
    case GRX_TEXT_HALIGN_LEFT:
        x_offset = 0;
        break;
    case GRX_TEXT_HALIGN_CENTER:
        x_offset = grx_font_get_text_width(options->font, text) / 2;
        break;
    case GRX_TEXT_HALIGN_RIGHT:
        x_offset = grx_font_get_text_width(options->font, text);
        break;
    default:
        g_return_if_reached();
    }

    switch (options->v_align) {
    case GRX_TEXT_VALIGN_TOP:
        y_offset = options->font->face->size->metrics.ascender >> 6;
        break;
    case GRX_TEXT_VALIGN_MIDDLE:
        y_offset = ((options->font->face->size->metrics.ascender
                     + options->font->face->size->metrics.descender) >> 6) / 2;
        break;
    case GRX_TEXT_VALIGN_BASELINE:
        y_offset = 0;
        break;
    case GRX_TEXT_VALIGN_BOTTOM:
        y_offset = options->font->face->size->metrics.descender >> 6;
        break;
    default:
        g_return_if_reached();
    }

    for (; (c = g_utf8_get_char(text)) != '\0'; text = g_utf8_next_char(text)) {
        glyph = grx_font_get_glyph(options->font, c);
        if (!glyph || !glyph->is_mono) {
            continue;
        }
        // some fonts have a space without any pixels
        if (glyph->width && glyph->rows) {
            mem.plane0 = (guint8 *)glyph->bitmap;
            grx_context_new_full(GRX_FRAME_MODE_RAM_1BPP, glyph->pitch * 8,
                                 glyph->rows, &mem, &ctx);
            grx_bit_blt_1bpp(x + glyph->left - x_offset,
                             y - glyph->top + y_offset, &ctx, 0, 0,
                             glyph->width, glyph->rows,
                             options->fg_color, options->bg_color);
        }
        x += glyph->advance_x;
        y += glyph->advance_y;
    }
}
