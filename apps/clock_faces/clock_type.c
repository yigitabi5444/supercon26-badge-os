#include <stdint.h>
#include "clock_draw.h"

typedef struct { uint16_t offset; uint8_t advance; } clock_glyph_t;
typedef struct {
    const clock_glyph_t *glyphs;
    const uint8_t *spans;
    int first, last, em;
} clock_font_t;

#include "clock_fonts.inc"

static const clock_font_t *const fonts[] = {
    [CLOCK_MONO] = &mono_font, [CLOCK_HEAVY] = &heavy_font, [CLOCK_SERIF] = &serif_font,
};

static const clock_glyph_t *glyph(const clock_font_t *font, unsigned char ch)
{
    return ch >= font->first && ch <= font->last ? &font->glyphs[ch - font->first] : NULL;
}

int clock_type_width(enum clock_typeface face, const char *s, int size)
{
    const clock_font_t *font = fonts[face];
    int width = 0;
    for (; *s; s++) {
        const clock_glyph_t *g = glyph(font, *s);
        width += g ? g->advance : font->em / 2;
    }
    return width * size / font->em;
}

static void label(clock_rect_t r, enum clock_typeface face, const char *s, int x, int y,
                  int size, int align, bool ink, bool invert)
{
    const clock_font_t *font = fonts[face];
    int width = clock_type_width(face, s, size);
    if (align == CLOCK_CENTER) x -= width / 2;
    if (align == CLOCK_END) x -= width;
    int advance = 0;
    for (; *s; s++) {
        const clock_glyph_t *g = glyph(font, *s);
        if (!g) { advance += font->em / 2; continue; }
        const uint8_t *p = font->spans + g->offset, *end = font->spans + (g + 1)->offset;
        int row = 0;
        while (p < end) {
            int next_row = row + *p++;
            int count = *p++;
            int top = y + row * size / font->em;
            int height = y + next_row * size / font->em - top;
            for (int i = 0; i < count; i++) {
                int left = advance + *p++ - 2, right = left + *p++;
                int start = x + left * size / font->em;
                int span = x + right * size / font->em - start;
                if (invert) clock_invert(r, start, top, span, height);
                else clock_fill(r, start, top, span, height, ink);
            }
            row = next_row;
        }
        advance += g->advance;
    }
}

void clock_type_label(clock_rect_t r, enum clock_typeface face, const char *s,
                      int x, int y, int size, int align, bool ink)
{
    label(r, face, s, x, y, size, align, ink, false);
}

void clock_type_xor(clock_rect_t r, enum clock_typeface face, const char *s,
                    int x, int y, int size, int align)
{
    label(r, face, s, x, y, size, align, false, true);
}
