#include "types.h"
#include <ata.h>
#include <fs.h>
#include <kprint.h>
#include <kstring.h>
#include <pmm.h>

uint32 fs_index_lookup(fs_index_t *index, uint32 sector) {

  while (1) {
    for (uint32 i = 0; index->extents[i].start; i++) {
      uint32 count = index->extents[i].count;
      if (sector < count) {
        return index->extents[i].start + sector;
      }
      sector -= count;
    }
    if (!index->next)
      break;
    ata_read_sector(index->next, index);
  }
  return 0;
}

uint32 fs_index_grow(fs_index_t *index, uint32 index_lba) {

  uint32 i;
  while (1) {
    i = 0;
    while (index->extents[i].start && i < FS_EXTENTS_MAX)
      i++;
    if (!index->next)
      break;
    index_lba = index->next;
    ata_read_sector(index_lba, index);
  }
  if (i >= FS_EXTENTS_MAX) {
    fs_extent_t extent;
    extent.count = 1;
    fs_alloc_extent(&extent);
    if (!extent.start)
      return 0;
    index->next = extent.start;
    ata_write_sector(index_lba, index);
    fs_bitmap_flush();
    bezero(index, fs_sector_size());
    index_lba = extent.start;
    i = 0;
  }
  index->extents[i].count = 5;
  fs_alloc_extent(&index->extents[i]);
  if (!index->extents[i].count)
    return 0;
  ata_write_sector(index_lba, index);
  fs_bitmap_flush();
  return index->extents[i].start;
}

uint32 fs_map_sector(uint32 index_lba, uint32 sec_id) {
  fs_index_t *index = pmm_alloc(1);
  if (!index)
    return 0;

  ata_read_sector(index_lba, index);
  uint32 lba = fs_index_lookup(index, sec_id);
  if (!lba) {
    ata_read_sector(index_lba, index);
    lba = fs_index_grow(index, index_lba);
  }
  pmm_free(index, 1);
  return lba;
}

typedef struct {
  wbuf_t *name;
  fs_node_t *n;
} fs_lookup_t;

int fs_check(fs_node_t *node, void *ctx) {

  fs_lookup_t *lookup = ctx;
  if (memcmp(node->entry.name, lookup->name->ptr, lookup->name->len))
    return 0;
  memcpy(node, lookup->n, sizeof(fs_node_t));
  return 1;
}

int32 fs_entry_find(int8 *path, fs_node_t *node) {
  int32 is_found = -1;
  if (path[0] != '/') {
    LOG("path should start with '/'\n");
    return -1;
  }
  uint32 path_len = strlen(path);
  int8 ptr[FS_NAME_MAX];
  wbuf_t name = {ptr, FS_NAME_MAX};
  uint32 si = 1;
  uint32 ei = 1;

  fs_lookup_t lookup;
  lookup.name = &name;
  lookup.n = node;
  memcpy(fs_root(), node, sizeof(fs_node_t));
  while (ei < path_len) {
    while (path[ei] && path[ei] != '/')
      ei++;
    bezero(name.ptr, name.len);
    name.len = ei - si;
    memcpy(path + si, name.ptr, name.len);
    fs_dir_iterate(node, fs_check, &lookup);
    ei++;
    si = ei;
  }
  uint32 last_entry_name_len = strlen(node->entry.name);
  char *last_entry_name = &path[path_len - last_entry_name_len];
  return memcmp(last_entry_name, node->entry.name, last_entry_name_len);
}
