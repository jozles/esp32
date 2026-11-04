#ifndef LINK_H
#define LINK_H
#include <stdint.h>

void     link_init(void);
void     link_wait(const uint8_t** buf, int* len);  // blocks until a valid packet is received
uint32_t link_errors(void);                         // packets dropped (length, sum, silence)

#endif
