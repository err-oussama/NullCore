#include "kprint.h"
#include <fs.h>
#include <kernel.h>
#include <keyboard.h>
#include <kstring.h>
#include <pmm.h>
#include <shell.h>
#include <vga_print.h>

static char cwd[64] = "/";

void shell_banner() { kprintf("%s$ ", cwd); }

void shell() {
  char *ring = kbd_ring_buffer();
  char *buff = pmm_alloc(1);
  uint32 tail = 0;
  uint32 i = 0;
  shell_banner();
  while (1) {
    if (tail == kbd_head()) {
      asm("hlt");
      continue;
    }

    buff[i] = ring[tail];
    kprint_cha(buff[i]);
    tail++;
    if (tail == PMM_FRAME_SIZE)
      tail = 0;

    if (buff[i] == '\n') {
      i = 0;
      if (!memcmp(buff, "clear\n", 6))
        vga_clear_screen();
      if (!memcmp(buff, "pwd\n", 4))
        kprintf("%s\n", cwd);
      if (!memcmp(buff, "ls\n", 3))
        fs_ls(cwd);
      shell_banner();

    } else
      i++;
  }
}
