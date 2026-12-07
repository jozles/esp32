#include <stdint.h>
#include <stddef.h>
#include "const.h"
#include "font6.h"

extern const glyph6_t font6_glyphs[];
extern const int font6_nb_glyphs;

// Accented capitals missing from the font: shown without their accent
static const uint16_t no_accent[][2] = {
    {0x00C0, 'A'}, {0x00C1, 'A'}, {0x00C2, 'A'}, {0x00C3, 'A'},     // À Á Â Ã
    {0x00C8, 'E'}, {0x00CA, 'E'}, {0x00CB, 'E'},                    // È Ê Ë
    {0x00CC, 'I'}, {0x00CD, 'I'}, {0x00CE, 'I'}, {0x00CF, 'I'},     // Ì Í Î Ï
    {0x00D2, 'O'}, {0x00D3, 'O'}, {0x00D4, 'O'}, {0x00D5, 'O'},     // Ò Ó Ô Õ
    {0x00D9, 'U'}, {0x00DA, 'U'}, {0x00DB, 'U'},                    // Ù Ú Û
    {0x00DD, 'Y'}, {0x0178, 'Y'},                                   // Ý Ÿ
};

static const glyph6_t* search(uint32_t cp)
{
    if (cp >= FONT_FIRST && cp <= FONT_LAST)
        return &font6_glyphs[cp - FONT_FIRST];
    int lo = FONT_LAST - FONT_FIRST + 1, hi = font6_nb_glyphs - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (font6_glyphs[mid].cp == cp) return &font6_glyphs[mid];
        if (font6_glyphs[mid].cp < cp) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}

// ASCII is stored first (index = cp - 32), the other characters follow, sorted.
const glyph6_t* font6_get(uint32_t cp)
{
    const glyph6_t* g = search(cp);
    if (g != NULL) return g;
    for (unsigned i = 0; i < sizeof(no_accent) / sizeof(no_accent[0]); i++)
        if (no_accent[i][0] == cp) return &font6_glyphs[no_accent[i][1] - FONT_FIRST];
    return &font6_glyphs[FONT_REPLACE - FONT_FIRST];
}
