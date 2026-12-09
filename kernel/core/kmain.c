#include <ata.h>
#include <fs.h>
#include <kernel.h>
#include <kprint.h>
#include <kstring.h>
#include <multiboot_metadata.h>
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

  /* fs_dir_new("/", "var"); */
  /* fs_dir_new("/", "sys"); */
  /* fs_dir_new("/", "dev"); */
  /* fs_dir_new("/", "etc"); */
  /* fs_dir_new("/", "srv"); */
  /* fs_dir_new("/", "mnt"); */
  /* fs_dir_new("/", "opt"); */
  /* fs_dir_new("/", "usr"); */
  /* fs_dir_new("/", "root"); */
  /* fs_dir_new("/", "run"); */
  /* fs_dir_new("/", "snap"); */
  /* fs_dir_new("/", "proc"); */
  /* fs_dir_new("/", "boot"); */
  /* fs_dir_new("/", "home"); */
  /* fs_dir_new("/", "lost+found"); */
  /**/
  /* fs_dir_new("/home", "err-oussama"); */
  /**/
  /* fs_dir_new("/home/err-oussama", "Work"); */
  /* fs_dir_new("/home/err-oussama", "Desktop"); */
  /* fs_dir_new("/home/err-oussama", "Pictures"); */
  /* fs_dir_new("/home/err-oussama", "Documents"); */
  /* fs_dir_new("/home/err-oussama", "Downloads"); */
  /**/
  /* fs_dir_new("/usr", "lib"); */
  /* fs_dir_new("/usr", "lib32"); */
  /* fs_dir_new("/usr", "lib64"); */
  /* fs_dir_new("/usr", "bin"); */
  /* fs_dir_new("/usr", "libx32"); */
  /**/
  /* fs_file_new("/usr/bin", "gcc"); */
  /* fs_file_new("/usr/bin", "gdb"); */
  /* fs_file_new("/usr/bin", "clang"); */
  /* fs_file_new("/usr/bin", "python"); */

  fs_ls("/");
  fs_ls("/usr");
  fs_ls("/usr/bin");
  fs_ls("/home/err-oussama");
  fs_entry_delete("/usr/bin");
}
