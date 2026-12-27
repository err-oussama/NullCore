#include "kprint.h"
#include "types.h"
#include <fs.h>
#include <kernel.h>
#include <keyboard.h>
#include <kstring.h>
#include <pmm.h>
#include <shell.h>
#include <vga_print.h>

static char cwd[64] = "/";

void shell_banner() { kprintf("%s$ ", cwd); }

void set_first_parm_name(char *cmd, char *s, uint32 i) {
  uint32 j = 0;

  while (cmd[i] && cmd[i] == ' ')
    i++;
  while (cmd[i] && cmd[i] != ' ' && cmd[i] != '\n') {
    s[j] = cmd[i];
    j++;
    i++;
  }
}

void touch(char *cmd) {
  char file_name[64];
  bezero(file_name, 64);
  set_first_parm_name(cmd, file_name, 6);
  for (uint32 i = 0; file_name[i]; i++)
    if (file_name[i] == '/')
      return;
  fs_file_new(cwd, file_name);
}

void mkdir(char *cmd) {
  char file_name[64];
  bezero(file_name, 64);
  set_first_parm_name(cmd, file_name, 6);
  for (uint32 i = 0; file_name[i]; i++)
    if (file_name[i] == '/')
      return;

  fs_dir_new(cwd, file_name);
}

void cd(char *cmd) {
  char file_name[64];
  bezero(file_name, 64);
  set_first_parm_name(cmd, file_name, 3);
  if (!memcmp(file_name, "..", 3)) {
    uint32 i = strlen(cwd);
    while (cwd[--i] != '/')
      cwd[i] = 0;
    if (i)
      cwd[i] = 0;
    return;
  }
  char *full_path = pmm_alloc(1);
  bezero(full_path, PMM_FRAME_SIZE);
  uint32 cwd_len = strlen(cwd);
  memcpy(cwd, full_path, cwd_len);
  uint32 f = 0;
  if (cwd[cwd_len - 1] != '/') {
    memcpy("/", full_path + cwd_len, 1);
    f = 1;
  }
  uint32 file_name_len = strlen(file_name);
  memcpy(file_name, full_path + cwd_len + f, file_name_len);

  if (!fs_is_dir(full_path))
    memcpy(full_path, cwd, cwd_len + file_name_len + f);

  pmm_free(full_path, 1);
}

void set_full_path(char *file_name, char *full_path) {
  bezero(full_path, PMM_FRAME_SIZE);
  uint32 cwd_len = strlen(cwd);
  memcpy(cwd, full_path, cwd_len);
  uint32 f = 0;
  if (cwd[cwd_len - 1] != '/') {
    memcpy("/", full_path + cwd_len, 1);
    f = 1;
  }
  uint32 file_name_len = strlen(file_name);
  memcpy(file_name, full_path + cwd_len + f, file_name_len);
}

void rm(char *cmd) {
  char file_name[64];
  bezero(file_name, 64);
  set_first_parm_name(cmd, file_name, 3);
  if (!strlen(file_name))
    return;
  for (uint32 i = 0; file_name[i]; i++)
    if (file_name[i] == '/')
      return;
  if (!memcmp(file_name, "..", 3)) {
    uint32 i = strlen(cwd);
    while (cwd[--i] != '/')
      cwd[i] = 0;
    return;
  }
  char *full_path = pmm_alloc(1);
  set_full_path(file_name, full_path);
  uint32 full_path_len = strlen(full_path);
  for (uint32 i = 0; i < full_path_len - 1; i++)
    if (full_path[i] == '/' && full_path[i + 1] == '/')
      return;
  kprintf("[RM]%s\n", full_path);
  if (strlen(full_path) > 1)
    fs_rm(full_path);
  else
    kprintf("[RM] not allowed to remove '/'");

  pmm_free(full_path, 1);
}

void echo(char *cmd) {
  char file_name[64];
  bezero(file_name, 64);
  set_first_parm_name(cmd, file_name, 5);
  for (uint32 i = 0; file_name[i]; i++)
    if (file_name[i] == '/')
      return;

  uint32 file_name_len = strlen(file_name);
  uint32 data_len = strlen(cmd) - (file_name_len + 7);
  char *data = cmd + file_name_len + 6;
  char *full_path = pmm_alloc(1);
  set_full_path(file_name, full_path);
  fs_write(full_path, MAX_INT, (rbuf_t){data, data_len});
  pmm_free(full_path, 1);
}

void cat(char *cmd) {
  char file_name[64];
  bezero(file_name, 64);
  set_first_parm_name(cmd, file_name, 4);
  for (uint32 i = 0; file_name[i]; i++)
    if (file_name[i] == '/')
      return;
  char *full_path = pmm_alloc(1);
  set_full_path(file_name, full_path);
  char *buff = pmm_alloc(1);
  bezero(buff, PMM_FRAME_SIZE);

  uint32 r = fs_read(full_path, 0, (wbuf_t){buff, PMM_FRAME_SIZE});
  buff[r] = 0;
  kprint_cha('\'');
  kprint_str(buff);
  kprint_cha('\'');
  kprint_cha('\n');

  pmm_free(full_path, 1);
  pmm_free(buff, 1);
}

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

    if (ring[tail] == '\b') {
      tail++;
      if (!i)
        continue;
      i--;
      buff[i] = ' ';
      kprint_cha('\b');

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
      else if (!memcmp(buff, "pwd\n", 4))
        kprintf("%s\n", cwd);
      else if (!memcmp(buff, "ls\n", 3))
        fs_ls(cwd);
      else if (!memcmp(buff, "touch ", 6))
        touch(buff);
      else if (!memcmp(buff, "mkdir ", 6))
        mkdir(buff);
      else if (!memcmp(buff, "cd ", 3))
        cd(buff);
      else if (!memcmp(buff, "rm ", 3))
        rm(buff);
      else if (!memcmp(buff, "echo ", 5))
        echo(buff);
      else if (!memcmp(buff, "cat ", 4))
        cat(buff);
      else
        kprintf("not supported cmd\n");

      bezero(buff, i);
      shell_banner();

    } else
      i++;
  }
}
