#!/bin/sh
# PC test of the decoder and the drawing (no ESP needed): gcc + images boot.ppm, test2.ppm
M=../main
gcc -Wall -Wextra -O2 -I$M -I. test_pc.c lcd_pc.c $M/render.c $M/decoder.c \
    $M/boot_screen.c $M/font2.c $M/font2_data.c -lm -o test_pc && ./test_pc
