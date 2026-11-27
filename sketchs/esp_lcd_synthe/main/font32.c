#include <stdint.h>
#include "const.h"
#include "font32.h"

extern const glyph32_t font32_glyphs[];
extern const int font32_nb_glyphs;

// Same layout as font 2: ASCII first (index = cp - 32), extra characters follow, sorted.
const glyph32_t* font32_get(uint32_t cp)
{
    if (cp >= FONT_FIRST && cp <= FONT_LAST)
        return &font32_glyphs[cp - FONT_FIRST];
    int lo = FONT_LAST - FONT_FIRST + 1, hi = font32_nb_glyphs - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (font32_glyphs[mid].cp == cp) return &font32_glyphs[mid];
        if (font32_glyphs[mid].cp < cp) lo = mid + 1; else hi = mid - 1;
    }
    return &font32_glyphs[FONT_REPLACE - FONT_FIRST];
}
