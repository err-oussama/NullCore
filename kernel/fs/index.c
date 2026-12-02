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

int32 fs_find_entry(int8 *path, fs_node_t *node) {

  int32 is_found = -1;

  if (path[0] != '/') {
    LOG("path should start with '/'\n");
    return -1;
  }

  if (!memcmp(path, fs_root()->entry.name, 2)) {
    memcpy(fs_root(), node, sizeof(fs_node_t));
    LOG("resolve: root node\n");
    return 0;
  }

  int8 name[FS_NAME_MAX];

  uint32 si = 1;
  uint32 ei = 1;

  fs_index_t *idx = pmm_alloc(1);
  if (!idx) {
    kprintf("pmm_alloc failed\n");
    return -1;
  }

  fs_entry_t *buff = pmm_alloc(1);
  if (!buff) {
    pmm_free(idx, 1);
    kprintf("pmm_alloc failed\n");
    return -1;
  }

  fs_entry_t entry;
  memcpy(fs_root(), &entry, sizeof(fs_entry_t));

  while (ei < strlen(path)) {
    while (path[ei] && path[ei] != '/')
      ei++;
    bezero(idx, PMM_FRAME_SIZE);
    bezero(name, FS_NAME_MAX);
    memcpy(path + si, name, ei - si);
    do {
      ata_read_sector(entry.index_lba, idx);
      for (uint32 extent_i = 0; extent_i < FS_EXTENTS_MAX; extent_i++) {
        fs_extent_t *extent = &idx->extents[extent_i];
        if (!extent->start)
          break;
        uint32 start = extent->start;
        uint32 end = extent->start + extent->count;
        for (uint32 sec = start; sec < end; sec++) {
          ata_read_sector(sec, buff);
          uint32 offset = 0;
          for (uint32 entry_i = 0; entry_i < 8; entry_i++) {
            if (!buff[entry_i].index_lba)
              break;
            if (memcmp(buff[entry_i].name, name, ei - si)) {
              offset += sizeof(fs_entry_t);
              continue;
            }
            memcpy(&buff[entry_i], &entry, sizeof(fs_entry_t));
            if (ei < strlen(path))
              continue;
            memcpy(&buff[entry_i], &node->entry, sizeof(fs_entry_t));
            node->entry_lba = sec;
            node->entry_offset = offset;
            is_found = 0;
            goto end;
          }
        }
      }
    } while (idx->next);

    ei++;
    si = ei;
    LOG("s: %u\n", si);
  }
end:
  pmm_free(idx, 1);
  pmm_free(buff, 1);
  return is_found;
}
