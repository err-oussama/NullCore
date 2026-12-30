#include <ata.h>
#include <eth.h>
#include <fs.h>
#include <kernel.h>
#include <kprint.h>
#include <kstring.h>
#include <multiboot_metadata.h>
#include <pmm.h>
#include <shell.h>
#include <task.h>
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

  create_task(eth_listenr);
  /* shell(); */
}
