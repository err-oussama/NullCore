#include "types.h"
#include <keyboard.h>
#include <kprint.h>
#include <kstring.h>
#include <pic.h>
#include <pmio.h>
#include <pmm.h>

static char kbd_map_normal[] = {
    0,   0,   '1',  '2', '3',  '4', '5', '6',  '7', '8', '9', '0',
    '-', '=', '\b', ' ', 'q',  'w', 'e', 'r',  't', 'y', 'u', 'i',
    'o', 'p', '[',  ']', '\n', 0,   'a', 's',  'd', 'f', 'g', 'h',
    'j', 'k', 'l',  ';', '\'', '`', 0,   '\\', 'z', 'x', 'c', 'v',
    'b', 'n', 'm',  ',', '.',  '/', 0,   0,    0,   ' '};

static char kbd_map_shift[] = {
    0,   0,   '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+',  '\b',
    ' ', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,   '|',  'Z',
    'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,   0,   0,   ' '};

_Static_assert(sizeof(kbd_map_shift) == sizeof(kbd_map_normal),
               "kbd_map_shift and kbd_map_normal must have the same size");

static char *scancode_map = kbd_map_normal;

static char *ring_buffer;
static uint32 head;

char *kbd_ring_buffer() { return ring_buffer; };
uint32 kbd_head() { return head; };

uint32 kbd_init() {
  ring_buffer = pmm_alloc(1);
  if (!ring_buffer)
    return 0;
  bezero(ring_buffer, PMM_FRAME_SIZE);
  return 1;
}

void keyboard_handler() {
  uint8 scancode = inb(0x60);
  if (scancode == 54 || scancode == 42)
    scancode_map = kbd_map_shift;
  else if (scancode == 182 || scancode == 170)
    scancode_map = kbd_map_normal;

  if (!(scancode & 0x80)) {
    if (scancode >= sizeof(kbd_map_normal))
      goto end;
    if (scancode_map[scancode]) {
      ring_buffer[head] = scancode_map[scancode];
      head++;
    }
    if (head == PMM_FRAME_SIZE)
      head = 0;
  }
end:
  pic_send_eoi(0x1);
}
