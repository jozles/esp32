#ifndef LINK_H
#define LINK_H
#include <stdint.h>

void link_init(void);
void link_wait(const uint8_t** buf, int* len);  // blocks until an order is received
void link_release(void);                        // gives the buffer back to the SPI slave

#endif
