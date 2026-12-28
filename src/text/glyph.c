/*
 * glyph.c - load and cache the glyphs of a font
 *
 * Copyright (c) 2026 David Lechner <david@lechnology.com>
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

#include <string.h>

#include <glib.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include "text.h"

static GrxGlyph *load_glyph(GrxFont *font, gunichar c)
{
    FT_GlyphSlot slot;
    GrxGlyph *glyph;
    gboolean is_mono;
    gsize size;

    if (FT_Load_Glyph(font->face, FT_Get_Char_Index(font->face, c), FT_LOAD_DEFAULT)) {
        return NULL;
    }

    slot = font->face->glyph;
    is_mono = slot->format == FT_GLYPH_FORMAT_BITMAP
        && slot->bitmap.pixel_mode == FT_PIXEL_MODE_MONO
        && slot->bitmap.pitch >= 0;
    size = is_mono ? (gsize)slot->bitmap.pitch * slot->bitmap.rows : 0;

    glyph = g_malloc(sizeof(*glyph) + size);
    glyph->left = slot->bitmap_left;
    glyph->top = slot->bitmap_top;
    glyph->advance_x = slot->advance.x >> 6;
    glyph->advance_y = slot->advance.y >> 6;
    glyph->width = slot->bitmap.width;
    glyph->rows = slot->bitmap.rows;
    glyph->pitch = slot->bitmap.pitch;
    glyph->is_mono = is_mono;
    if (size) {
        memcpy(glyph->bitmap, slot->bitmap.buffer, size);
    }

    return glyph;
}

/*
 * Gets the glyph for a character. It is loaded the first time only and belongs
 * to the font.
 *
 * Returns NULL if the glyph could not be loaded.
 */
const GrxGlyph *grx_font_get_glyph(GrxFont *font, gunichar c)
{
    GrxGlyph *glyph;

    if (c < G_N_ELEMENTS(font->latin1_glyphs)) {
        if (!font->latin1_glyphs[c]) {
            font->latin1_glyphs[c] = load_glyph(font, c);
        }
        return font->latin1_glyphs[c];
    }

    if (!font->glyphs) {
        font->glyphs = g_hash_table_new_full(NULL, NULL, NULL, g_free);
    }

    glyph = g_hash_table_lookup(font->glyphs, GUINT_TO_POINTER(c));
    if (!glyph) {
        glyph = load_glyph(font, c);
        if (glyph) {
            g_hash_table_insert(font->glyphs, GUINT_TO_POINTER(c), glyph);
        }
    }

    return glyph;
}

void grx_font_free_glyphs(GrxFont *font)
{
    for (gsize i = 0; i < G_N_ELEMENTS(font->latin1_glyphs); i++) {
        g_free(font->latin1_glyphs[i]);
    }
    if (font->glyphs) {
        g_hash_table_destroy(font->glyphs);
    }
}
