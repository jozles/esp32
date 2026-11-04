#include <stdint.h>
#include "const.h"
#include "font2.h"

extern const glyph_t font2_glyphs[];
extern const int font2_nb_glyphs;

// ASCII is stored first (index = cp - 32), extra characters follow, sorted.
const glyph_t* font2_get(uint32_t cp)
{
    if (cp >= FONT_FIRST && cp <= FONT_LAST)
        return &font2_glyphs[cp - FONT_FIRST];
    int lo = FONT_LAST - FONT_FIRST + 1, hi = font2_nb_glyphs - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (font2_glyphs[mid].cp == cp) return &font2_glyphs[mid];
        if (font2_glyphs[mid].cp < cp) lo = mid + 1; else hi = mid - 1;
    }
    return &font2_glyphs[FONT_REPLACE - FONT_FIRST];
}
