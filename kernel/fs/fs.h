#ifndef FS_H
#define FS_H
#include <types.h>

void fs_disk_init();

uint32 fs_read(char *path, uint32 offset, wbuf_t buffer);
uint32 fs_write(char *path, uint32 offset, rbuf_t data);

int32 fs_is_dir(int8 *path);

void fs_dir_new(char *parent_abs_path, char *dir_name);
void fs_file_new(char *parent_abs_path, char *file_name);

void fs_rm(char *path);
void fs_ls(char *path);

#endif
