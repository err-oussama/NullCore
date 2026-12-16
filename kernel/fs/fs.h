#ifndef FS_H
#define FS_H
#include <types.h>

#define FS_MAGIC "NULL-_-CORE_-_FS"
#define FS_MAGIC_LEN 0x10
#define FS_VERSION 0

#define FS_EXTENTS_MAX 63
#define FS_ENTRY_MAX 8 // 512 / 64; 512 sector size; 64 entry size
#define FS_NAME_MAX 54

#define FS_ENTRY_TYPE_FILE 0x1
#define FS_ENTRY_TYPE_DIR 0x2

#define FS_PATH_SEP '/'
#define FS_ROOT_PATH "/"

typedef struct {
  uint32 sector_count;
  uint32 sector_size;
} fs_disk_t;

typedef struct __attribute__((packed)) {
  uint32 start;
  uint32 count;
} fs_extent_t;

typedef struct __attribute__((packed)) {
  uint32 next; // Next index sector LBA; 0 = last one.
  uint32 padding;
  fs_extent_t extents[FS_EXTENTS_MAX];
} fs_index_t;

typedef struct __attribute__((packed)) {
  uint32 index_lba;
  uint32 size;
  uint8 type;
  int8 name[FS_NAME_MAX + 1];
} fs_entry_t;

typedef struct __attribute__((packed)) {
  fs_entry_t entry;
  uint32 entry_lba;
  uint32 entry_offset;
} fs_node_t;

typedef struct __attribute__((packed)) {
  uint8 magic[FS_MAGIC_LEN];
  uint32 version;
  uint32 sector_count;
  uint32 sector_size;
  uint32 bitmap_start;
  uint32 bitmap_sectors;
  uint32 bitmap_bytes;
  uint32 data_start;
  fs_node_t root;
} fs_superblock_t;

typedef struct {
  fs_disk_t disk;
  fs_superblock_t sb;
  uint8 *bitmap;
  uint32 bitmap_frames;
} fs_t;

typedef struct {
  uint32 sector;
  uint32 offset;
} fs_loc_t;

typedef int (*fs_node_callback_t)(fs_node_t *node, fs_node_t *parent,
                                  void *ctx);

_Static_assert(sizeof(fs_node_t) == 72, "fs_entry_t must be 72 byte");
_Static_assert(sizeof(fs_entry_t) == 64, "fs_entry_t must be 64 byte");
_Static_assert(sizeof(fs_extent_t) == 8, "fs_extent_t must be 8 byte");

void fs_disk_init();

void fs_entry_new(int8 *path, int8 *name, uint8 type);
// int32 fs_entry_find(int8 *path, fs_node_t *node);
int32 fs_entry_find(int8 *path, fs_node_t *node, fs_node_t *parent);

void fs_entry_delete(int8 *path);

void fs_ls(int8 *path);

uint32 fs_get_lba(fs_index_t *index, uint32 sector);
uint32 fs_sector_size();
fs_node_t *fs_root();
fs_superblock_t *fs_superblock();
fs_t *fs_fs();

uint32 fs_read(int8 *path, uint32 offset, wbuf_t buffer);
uint32 fs_read_h(uint32 index_lba, uint32 offset, wbuf_t buffer);
void fs_write(fs_node_t *node, uint32 offset, rbuf_t data);
void fs_sys_write(char *path, uint32 a, uint32 offset, rbuf_t data);
uint32 fs_node_update(fs_node_t *node, uint32 offset, fs_loc_t loc,
                      rbuf_t data);

void fs_dir_iterate(fs_node_t *node, fs_node_callback_t callback, void *ctx);

void fs_alloc_extent(fs_extent_t *extent);
void fs_free_extent(fs_extent_t *extent);

void fs_mark_used(uint32 lba);
void fs_mark_free(uint32 lba);

void fs_bitmap_load();
void fs_bitmap_flush();

uint32 fs_sectors_needed(uint32 size);

uint32 fs_map_sector(uint32 index_lba, uint32 sec_id);
void fs_node_dump(fs_node_t *n);

void fs_dir_new(char *parent_abs_path, char *dir_name);
void fs_file_new(char *parent_abs_path, char *file_name);

uint32 fs_index_grow(fs_index_t *index, uint32 index_lba);
#endif
