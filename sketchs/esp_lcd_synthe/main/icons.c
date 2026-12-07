#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "const.h"
#include "icons.h"

static icon_t icons[LNK_ICON_NB];
static int    pool_used = 0;            // bytes taken by the loaded pictograms

// Order B: number, width, height, pixels. Loading a number again replaces the pictogram.
int icon_load(const uint8_t* d, int n)
{
    if (n < 3) return DEC_ERR_LEN;
    int num = d[0], w = d[1], h = d[2];
    if (num >= LNK_ICON_NB || w == 0 || h == 0) return DEC_ERR_VALUE;
    int bytes = h * ((w + 7) / 8);
    if (bytes > LNK_ICON_MAX_BYTES) return DEC_ERR_VALUE;
    if (n != 3 + bytes) return DEC_ERR_LEN;
    icon_t* ic = &icons[num];
    int old = ic->bits ? ic->h * ((ic->w + 7) / 8) : 0;
    if (pool_used - old + bytes > LNK_ICON_POOL_BYTES) return DEC_ERR_VALUE;    // memory reserve full
    uint8_t* b = malloc(bytes);
    if (b == NULL) return DEC_ERR_VALUE;
    memcpy(b, d + 3, bytes);
    free(ic->bits);
    ic->bits = b; ic->w = w; ic->h = h;
    pool_used += bytes - old;
    return DEC_OK;
}

const icon_t* icon_get(int num)
{
    if (num < 0 || num >= LNK_ICON_NB || icons[num].bits == NULL) return NULL;
    return &icons[num];
}

int icon_pixel(const icon_t* ic, int r, int c)
{
    return (ic->bits[r * ((ic->w + 7) / 8) + (c >> 3)] >> (7 - (c & 7))) & 1;
}
