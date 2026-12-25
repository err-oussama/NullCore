#include "types.h"
#include <ata.h>
#include <fs.h>
#include <fs_internal.h>
#include <kprint.h>
#include <kstring.h>
#include <pmm.h>

static fs_t fs;

static void fs_superblock_dump(fs_superblock_t *superblock) {
  kprintf("----------superblock----------\n");
  kprintf("magic        : ");
  for (uint32 i = 0; i < FS_MAGIC_LEN; i++)
    kprint_cha(superblock->magic[i]);

  kprintf("\n");
  kprintf("version      : %u\n", superblock->version);
  kprintf("sector count : %u\n", superblock->sector_count);
  kprintf("sector size  : %u\n", superblock->sector_size);
  kprintf("bitmap start : %u\n", superblock->bitmap_start);
  kprintf("bitmap bytes : %u\n", superblock->bitmap_bytes);
  kprintf("root dir     : %u\n", superblock->root.entry.index_lba);
  kprintf("root size    : %u\n", superblock->root.entry.size);
  kprintf("data start   : %u\n", superblock->data_start);

  kprintf("------------------------------\n");
}

char *fs_entry_type_name(uint32 type) {
  switch (type) {
  case FS_ENTRY_TYPE_DIR:
    return "dir";
  case FS_ENTRY_TYPE_FILE:
    return "file";
  default:
    return "?";
  }
}

void fs_node_dump(fs_node_t *n) {

  kprintf("---------- node ----------\n");
  kprintf("name: %q type: %s\n", n->entry.name,
          fs_entry_type_name(n->entry.type));
  kprintf("size: %u bytes, index_lba: %u\n", n->entry.size, n->entry.index_lba);
  kprintf("entry at: lba %u + %u  (disk byte 0x%x)\n", n->entry_lba,
          n->entry_offset, n->entry_lba * fs_sector_size() + n->entry_offset);
  kprintf("--------------------------\n");
}
static void fs_format() {

  // how many sector the superblock and rood dir will take;
  uint32 fixed_sectors_bytes = fs.disk.sector_size * 2;
  uint32 bitmap_bytes =
      (fs.disk.sector_count / 8) + (fs.disk.sector_count % 8 ? 1 : 0);
  uint32 sec_needed = fs_sectors_needed(bitmap_bytes);
  uint32 frame_count = pmm_frame_for(bitmap_bytes + fixed_sectors_bytes);

  void *buff = pmm_alloc(frame_count);
  if (!buff)
    return;
  bezero(buff, frame_count * PMM_FRAME_SIZE);

  fs_superblock_t *superblock = buff;

  memcpy(FS_MAGIC, superblock->magic, FS_MAGIC_LEN);
  superblock->version = FS_VERSION;
  superblock->sector_count = fs.disk.sector_count;
  superblock->sector_size = fs.disk.sector_size;
  superblock->bitmap_start = 1;
  superblock->bitmap_sectors = sec_needed;
  superblock->bitmap_bytes = bitmap_bytes;
  superblock->root.entry.index_lba = superblock->bitmap_start + sec_needed;
  superblock->root.entry.size = 0;
  superblock->root.entry.name[0] = '/';
  superblock->root.entry.name[1] = 0;
  superblock->root.entry.type = FS_ENTRY_TYPE_DIR;
  superblock->root.entry_lba = 0;
  superblock->root.entry_offset = (void *)&fs.sb.root - (void *)&fs.sb;
  superblock->data_start = superblock->root.entry.index_lba + 1;

  fs.bitmap = buff + fs.disk.sector_size;
  for (uint32 i = 0; i < superblock->data_start; i++)
    fs_mark_used(i);

  ata_write_sectors(0, superblock->data_start, buff);
  memcpy(superblock, &fs.sb, sizeof(fs_superblock_t));
  fs_bitmap_load();

  void *buffer = pmm_alloc(1);
  bezero(buffer, PMM_FRAME_SIZE);
  fs_index_grow(buffer, superblock->root.entry.index_lba);
  pmm_free(buffer, 1);
  pmm_free(buff, frame_count);
}

uint32 fs_sector_size() { return fs.disk.sector_size; }
fs_node_t *fs_root() { return &fs.sb.root; }
fs_superblock_t *fs_superblock() { return &fs.sb; }
fs_t *fs_fs() { return &fs; }

uint32 fs_sectors_needed(uint32 size) {
  return size / fs_sector_size() + (size % fs_sector_size() ? 1 : 0);
}

void fs_disk_init() {
  fs.disk.sector_count = ata_sector_count();
  fs.disk.sector_size = ATA_SECTOR_SIZE;
  uint8 *sector = pmm_alloc(1);
  if (!sector)
    return;

  ata_read_sector(0, sector);
  memcpy(sector, &fs.sb, sizeof(fs_superblock_t));
  if (fs.sb.sector_count != fs.disk.sector_count ||
      fs.sb.sector_size != fs.disk.sector_size ||
      memcmp(fs.sb.magic, FS_MAGIC, FS_MAGIC_LEN))
    fs_format();
  pmm_free(sector, 1);

  fs_bitmap_load();
}

void fs_init_entry(fs_entry_t *entry, char *name, uint8 type) {
  uint16 name_size = strlen(name) + 1;
  if (name_size > FS_NAME_MAX || strchr(name, '/'))
    return;
  fs_extent_t extent = {.count = 1};
  fs_alloc_extent(&extent);
  if (!extent.start) {
    kprintf("allocation failed\n");
    return;
  }
  fs_bitmap_flush();

  bezero(entry, sizeof(fs_entry_t));
  memcpy(name, entry->name, name_size);
  entry->type = type;
  entry->index_lba = extent.start;

  void *buff = pmm_alloc(1);
  if (!buff)
    return;

  bezero(buff, PMM_FRAME_SIZE);
  ata_write_sector(entry->index_lba, buff);
  pmm_free(buff, 1);
}

typedef struct {
  uint32 is_exit;
  char *name;

} fs_new_t;

int fs_exist(fs_node_t *node, fs_node_t *parent, void *ctx) {
  fs_new_t *f = ctx;

  if (memcmp(f->name, node->entry.name, strlen(node->entry.name) + 1))
    return 0;

  f->is_exit = 1;

  return 1;
}

void fs_entry_new(int8 *path, int8 *name, uint8 type) {
  if (!fs.sb.root.entry.index_lba)
    return;

  fs_node_t node;
  if (fs_entry_find(path, &node, NULL))
    return;
  fs_new_t f;
  f.is_exit = 0;
  f.name = name;
  fs_dir_iterate(&node, fs_exist, &f);
  if (f.is_exit) {
    kprintf("enry already exist\n");
    return;
  }

  fs_entry_t entry;
  fs_init_entry(&entry, name, type);
  if (!entry.index_lba)
    return;
  fs_entry_write(&node, node.entry.size, (rbuf_t){&entry, sizeof(fs_entry_t)});
}

void fs_delete_node(fs_node_t *node, fs_node_t *parent) {

  uint32 index_lba = node->entry.index_lba;
  if (node->entry_lba == fs_root()->entry_lba)
    return;
  fs_index_t *index = pmm_alloc(1);
  if (!index)
    return;

  do {
    ata_read_sector(index_lba, index);
    for (uint32 extent_i = 0; extent_i < FS_EXTENTS_MAX; extent_i++)
      fs_free_extent(&index->extents[extent_i]);

    fs_mark_free(index_lba);
    index_lba = index->next;
  } while (index_lba);
  fs_bitmap_flush();

  char *buff = (char *)index;
  ata_read_sector(node->entry_lba, index);
  bezero(buff + node->entry_offset, sizeof(fs_entry_t));
  ata_write_sector(node->entry_lba, index);

  if (!parent->entry.index_lba)
    goto end;

  ata_read_sector(parent->entry_lba, index);
  parent->entry.size -= sizeof(fs_entry_t);
  memcpy(&parent->entry, buff + parent->entry_offset, sizeof(fs_entry_t));
  ata_write_sector(parent->entry_lba, index);

end:
  pmm_free(index, 1);
}

void fs_dir_iterate(fs_node_t *node, fs_node_callback_t callback, void *ctx) {
  if (!callback)
    return;

  fs_index_t *index = pmm_alloc(1);
  if (!index)
    return;

  fs_entry_t *entries = pmm_alloc(1);
  if (!entries)
    return;
  bezero(entries, PMM_FRAME_SIZE);

  fs_node_t n;
  uint32 index_lba = node->entry.index_lba;

  uint32 size = 0;
  uint32 node_size = node->entry.size;
  do {
    ata_read_sector(index_lba, index);
    for (uint32 extent_i = 0; extent_i < FS_EXTENTS_MAX; extent_i++) {
      fs_extent_t *extent = &index->extents[extent_i];
      uint32 start = extent->start;
      uint32 end = extent->start + extent->count;
      for (uint32 sec = start; sec < end; sec++) {
        ata_read_sector(sec, entries);
        uint32 offset = 0;
        for (uint32 entry_i = 0; entry_i < FS_ENTRY_MAX && size < node_size;
             entry_i++) {
          if (entries[entry_i].index_lba) {
            size += sizeof(fs_entry_t);
            memcpy(&entries[entry_i], &n.entry, sizeof(fs_entry_t));
            n.entry_lba = sec;
            n.entry_offset = offset % fs_sector_size();
            if (callback(&n, node, ctx))
              goto end;
          }
          offset += sizeof(fs_entry_t);
        }
      }
    }
    index_lba = index->next;
  } while (index_lba);

end:
  pmm_free(index, 1);
  pmm_free(entries, 1);
}

typedef struct {
  fs_node_t *stack;
  int i;
} fs_delete_t;

int fs_not_free(fs_node_t *node, void *ctx) {
  int *f = ctx;
  if (node->entry_lba) {
    *f = 1;
    return 1;
  }
  return 0;
}

int fs_check(fs_node_t *node, fs_node_t *parent, void *ctx) {
  fs_delete_t *de = ctx;

  if (node->entry.size && node->entry.type == FS_ENTRY_TYPE_DIR) {
    memcpy(node, &de->stack[++de->i], sizeof(fs_node_t));
    return 1;
  }
  fs_delete_node(node, parent);
  return 0;
}

void fs_dir_delete(fs_node_t *node) {
  fs_delete_t info;
  info.stack = pmm_alloc(1);

  if (!info.stack)
    return;

  info.i = 0;
  memcpy(node, info.stack, sizeof(fs_node_t));
  while (info.i >= 0) {
    int i = info.i;
    fs_node_t *n = &info.stack[i];
    fs_dir_iterate(n, fs_check, &info);
    if (i == info.i)
      info.i--;
  }

  pmm_free(info.stack, 1);
}

void fs_rm(int8 *path) {
  fs_node_t node;
  fs_node_t parent;
  if (fs_entry_find(path, &node, &parent)) {
    kprintf("no path: %q\n", path);
    return;
  }

  switch (node.entry.type) {
  case FS_ENTRY_TYPE_DIR:
    fs_dir_delete(&node);
  case FS_ENTRY_TYPE_FILE:
    fs_delete_node(&node, &parent);
    break;
  default:
    kprintf("[Error] fs_entry_delete unknown entry type\n");
  }
}

int fs_print_node(fs_node_t *n, fs_node_t *parent, void *ctx) {
  kprintf("[%s:%i] ", n->entry.name, n->entry.size);
  return 0;
}

void fs_ls(int8 *path) {
  fs_node_t node;
  if (fs_entry_find(path, &node, NULL)) {
    kprintf("no path: %q\n", path);
    return;
  }
  kprintf("%s: ", path);
  fs_dir_iterate(&node, fs_print_node, NULL);
  kprintf("\n");
}

void fs_dir_new(char *parent_abs_path, char *dir_name) {
  if (strlen(dir_name))
    fs_entry_new(parent_abs_path, dir_name, FS_ENTRY_TYPE_DIR);
}

void fs_file_new(char *parent_abs_path, char *file_name) {
  if (strlen(file_name))
    fs_entry_new(parent_abs_path, file_name, FS_ENTRY_TYPE_FILE);
}
int32 fs_is_dir(int8 *path) {
  fs_node_t node;
  if (fs_entry_find(path, &node, NULL)) {
    kprintf("no path: %q\n", path);
    return 1;
  }

  if (node.entry.type == FS_ENTRY_TYPE_DIR)
    return 0;
  return 1;
}
