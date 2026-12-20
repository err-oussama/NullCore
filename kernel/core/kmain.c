#include <ata.h>
#include <fs.h>
#include <kernel.h>
#include <kprint.h>
#include <kstring.h>
#include <multiboot_metadata.h>
#include <pmm.h>
#include <types.h>

void banner() {
  kprintf("==========================="
          "[ NullCore - File System ]"
          "===========================");
}

void fill_disk() {
  int8 name[50];
  bezero(name, 50);
  for (uint32 a = 0; a < 20; a++) {
    for (uint32 b = 0; b < 28; b++) {
      uint32 half = sizeof(name) / 2;
      memset(name, b + 'A', half);
      memset(name + half, b + 'a', half);
      fs_file_new("/", name);
    }
  }
}

void one() {

  int8 name[54];
  memset(name, '/', 25);
  memset(name + 25, 'Z', 28);
  fs_file_new("/", name);
}

void kmain(multiboot_info *boot_info) {
  init_kernel(boot_info);
  banner();
  fs_disk_init();

  char *data = "AAAAAAAAAAAAAAAA"
               "BBBBBBBBBBBBBBBB"
               "CCCCCCCCCCCCCCCC"
               "DDDDDDDDDDDDDDDD"
               "EEEEEEEEEEEEEEEE"
               "FFFFFFFFFFFFFFFF"
               "GGGGGGGGGGGGGGGG";
  uint32 size = strlen(data);
  kprintf("%u\n", size);
  uint32 count = 5;
  char *buff = pmm_alloc(count);
  fill_disk();
  fs_file_new("/", "file");
  for (uint32 i = 0; i < 100; i++)
    fs_write("/file", MAX_INT, (rbuf_t){data, size});

  fs_read("/file", 0, (wbuf_t){buff, 0x10});
  fs_rm("/");
  kprintf("%s\n", buff);

  pmm_free(buff, count);
}
