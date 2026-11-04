#ifndef BOOT_SCREEN_H
#define BOOT_SCREEN_H
#include <stdint.h>

int  frame_build(uint8_t* buf, char cmd, const uint8_t* data, int n);
void boot_screen(void);

#endif
