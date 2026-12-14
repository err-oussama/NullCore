#include "types.h"
#include <ata.h>
#include <fs.h>
#include <kprint.h>
#include <kstring.h>
#include <pmm.h>

typedef struct {
  wbuf_t *name;
  fs_node_t *n;
  fs_node_t *p;
} fs_find_ctx_t;

uint32 fs_index_ctx(fs_index_t *index, uint32 sector) {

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
  uint32 lba = fs_index_ctx(index, sec_id);
  if (!lba) {
    ata_read_sector(index_lba, index);
    lba = fs_index_grow(index, index_lba);
  }
  pmm_free(index, 1);
  return lba;
}

static int fs_find_cb(fs_node_t *node, fs_node_t *parent, void *ctx) {
  fs_find_ctx_t *cntx = ctx;
  if (memcmp(node->entry.name, cntx->name->ptr, cntx->name->len))
    return 0;
  memcpy(node, cntx->n, sizeof(fs_node_t));
  return 1;
}

int32 fs_entry_find(int8 *path, fs_node_t *node) {
  int32 is_found = -1;
  if (path[0] != '/')
    return LOG("path should start with '/'\n"), -1;
  int8 ptr[FS_NAME_MAX];
  wbuf_t name = {ptr, FS_NAME_MAX};

  fs_find_ctx_t ctx;
  ctx.name = &name;
  ctx.n = node;
  memcpy(fs_root(), node, sizeof(fs_node_t));
  do {
    bezero(name.ptr, FS_NAME_MAX);
    str_between(path, name.ptr, '/');
    name.len = strlen(name.ptr);
    if (!name.len)
      break;
    fs_dir_iterate(node, fs_find_cb, &ctx);
    path += name.len + 1;
  } while (ptr[0]);
  uint32 path_len = strlen(path);
  uint32 last_entry_name_len = strlen(node->entry.name);
  char *last_entry_name = &path[path_len - last_entry_name_len];
  return memcmp(last_entry_name, node->entry.name, last_entry_name_len);
}

static int fs_entry_and_parent_find_cb(fs_node_t *node, fs_node_t *parent,
                                       void *ctx) {
  fs_find_ctx_t *cntx = ctx;
  if (memcmp(node->entry.name, cntx->name->ptr, cntx->name->len))
    return 0;
  memcpy(parent, cntx->p, sizeof(fs_node_t));
  memcpy(node, cntx->n, sizeof(fs_node_t));
  return 1;
}

int32 fs_entry_and_parent_find(int8 *path, fs_node_t *node, fs_node_t *parent) {
  int32 is_found = -1;
  if (path[0] != '/')
    return LOG("path should start with '/'\n"), -1;
  int8 ptr[FS_NAME_MAX];
  wbuf_t name = {ptr, FS_NAME_MAX};

  fs_find_ctx_t ctx;
  ctx.name = &name;
  ctx.n = node;
  ctx.p = parent;
  bezero(parent, sizeof(fs_node_t));
  memcpy(fs_root(), node, sizeof(fs_node_t));
  do {
    bezero(name.ptr, FS_NAME_MAX);
    str_between(path, name.ptr, '/');
    name.len = strlen(name.ptr);
    if (!name.len)
      break;
    fs_dir_iterate(node, fs_entry_and_parent_find_cb, &ctx);
    path += name.len + 1;
  } while (ptr[0]);
  uint32 path_len = strlen(path);
  uint32 last_entry_name_len = strlen(node->entry.name);
  char *last_entry_name = &path[path_len - last_entry_name_len];
  return memcmp(last_entry_name, node->entry.name, last_entry_name_len);
}
