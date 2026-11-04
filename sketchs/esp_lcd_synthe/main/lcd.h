#ifndef LCD_H
#define LCD_H
#include <stdint.h>

void      lcd_init(void);
uint16_t* lcd_alloc(int nb_pixels);     // DMA-capable buffer
void      lcd_draw(int x, int y, int w, int h, const uint16_t* buf);  // asynchronous
void      lcd_wait_idle(void);          // wait until every lcd_draw buffer has been sent

#endif
