#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <types.h>

uint32 kbd_init();
char *kbd_ring_buffer();
uint32 kbd_head();

#endif
