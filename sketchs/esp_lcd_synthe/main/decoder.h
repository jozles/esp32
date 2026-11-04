#ifndef DECODER_H
#define DECODER_H
#include <stdint.h>

void decoder_init(void);
int  decoder_process(const uint8_t* buf, int len);
int  decoder_process_packet(const uint8_t* buf, int len, int* nb_orders);

#endif
