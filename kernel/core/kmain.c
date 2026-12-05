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
      fs_entry_new("/", name, FS_ENTRY_TYPE_FILE);
    }
  }
}

void one() {

  int8 name[54];
  memset(name, '/', 25);
  memset(name + 25, 'Z', 28);
  fs_entry_new("/", name, FS_ENTRY_TYPE_FILE);
}

void kmain(multiboot_info *boot_info) {
  init_kernel(boot_info);
  banner();
  fs_disk_init();

  /* fs_entry_new("/", "var", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "sys", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "dev", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "etc", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "srv", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "mnt", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "opt", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "usr", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "root", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "run", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "snap", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "proc", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "boot", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "home", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "media", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/", "lost+found", FS_ENTRY_TYPE_DIR); */
  /**/
  /* fs_entry_new("/home", "err-oussama", FS_ENTRY_TYPE_DIR); */
  /**/
  /* fs_entry_new("/home/err-oussama", "Work", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/home/err-oussama", "Desktop", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/home/err-oussama", "Pictures", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/home/err-oussama", "Documents", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/home/err-oussama", "Downloads", FS_ENTRY_TYPE_DIR); */
  /**/
  /* fs_entry_new("/usr", "lib", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/usr", "lib32", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/usr", "lib64", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/usr", "bin", FS_ENTRY_TYPE_DIR); */
  /* fs_entry_new("/usr", "libx32", FS_ENTRY_TYPE_DIR); */
  /**/
  /* fs_entry_new("/usr/bin", "gcc", FS_ENTRY_TYPE_FILE); */
  /* fs_entry_new("/usr/bin", "gdb", FS_ENTRY_TYPE_FILE); */
  /* fs_entry_new("/usr/bin", "clang", FS_ENTRY_TYPE_FILE); */
  /* fs_entry_new("/usr/bin", "python", FS_ENTRY_TYPE_FILE); */
  /**/
  /* fs_ls("/usr/bin"); */
  /* fs_ls("/usr"); */
  /* fs_ls("/home"); */
  /* fs_ls("/home/err-oussama"); */
  fs_entry_delete("/usr/bin");
}
