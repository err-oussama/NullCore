#include <ata.h>
#include <fs.h>
#include <kernel.h>
#include <keyboard.h>
#include <kprint.h>
#include <kstring.h>
#include <multiboot_metadata.h>
#include <pmm.h>
#include <types.h>

void banner() {
  kprintf("=============================="
          "[ NullCore - Shell ]"
          "==============================");
}

void kmain(multiboot_info *boot_info) {
  init_kernel(boot_info);
  banner();
  fs_disk_init();

  char *ring = kbd_ring_buffer();
  char *buff = pmm_alloc(1);
  uint32 tail = 0;
  uint32 i = 0;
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
      kprintf("%s", buff);
      bezero(buff, PMM_FRAME_SIZE);
      i = 0;
    } else
      i++;
  }
}
