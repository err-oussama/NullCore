#include "types.h"
#include <ata.h>
#include <fs_internal.h>
#include <kprint.h>
#include <kstring.h>
#include <pmm.h>

uint32 fs_entry_read(fs_node_t *node, uint32 offset, wbuf_t buffer) {

  bezero(buffer.ptr, buffer.len);

  uint32 sector_index = offset / fs_sector_size();
  uint32 count = 0;

  while (count < buffer.len && count < node->entry.size) {
    uint32 lba = fs_map_sector(node->entry.index_lba, sector_index);
    if (!lba)
      return count;
    ata_read_sector(lba, buffer.ptr);
    count += fs_sector_size();
    buffer.ptr += fs_sector_size() - 1;
    sector_index++;
  }
  if (count - node->entry.size < fs_fs()->disk.sector_size)
    return node->entry.size;
  return count;
}

uint32 fs_read(int8 *path, uint32 offset, wbuf_t buffer) {
  fs_node_t node;
  if (fs_entry_find(path, &node, NULL))
    return 0;
  if (offset > node.entry.size && !(buffer.len % fs_sector_size()))
    return 0;
  return fs_entry_read(&node, offset, buffer);
}

void fs_write(char *path, uint32 offset, rbuf_t data) {
  fs_node_t node;
  if (fs_entry_find(path, &node, NULL))
    return;

  if (node.entry.type != FS_ENTRY_TYPE_FILE)
    return;

  if (offset == MAX_INT) // append to end of the file
    fs_entry_write(&node, node.entry.size, data);
  else
    fs_entry_write(&node, offset, data);
}

uint32 fs_sector_update(fs_loc_t loc, rbuf_t data) {

  void *buff = pmm_alloc(1);
  if (!buff)
    return 1;

  uint32 size = data.len;
  uint32 i = loc.offset + data.len;
  if (fs_sector_size() < i)
    size = fs_sector_size() - loc.offset;

  ata_read_sector(loc.sector, buff);
  memcpy(data.ptr, buff + loc.offset, size);
  ata_write_sector(loc.sector, buff);
  pmm_free(buff, 1);
  return size;
}

uint32 fs_entry_write(fs_node_t *node, uint32 offset, rbuf_t data) {

  if (offset > node->entry.size)
    return 1;

  uint32 size = 0;
  uint32 len = data.len;
  uint32 written = 0;

  uint32 s = data.len + offset;
  if (s > node->entry.size)
    s -= node->entry.size;
  else
    s = 0;

  do {
    uint32 sector_index = offset / fs_sector_size();
    uint32 sector_offset = offset % fs_sector_size();

    uint32 lba = fs_map_sector(node->entry.index_lba, sector_index);
    if (!lba)
      break;
    written = fs_sector_update((fs_loc_t){lba, sector_offset}, data);
    size += written;

    sector_offset += written;
    offset += written;
    data.len -= written;
    data.ptr += written;
  } while (written);

  if (size != len)
    kprintf("fialed to write the whole data only write: %u\n", size);
  void *buff = pmm_alloc(1);
  if (!buff)
    return 1;

  bezero(buff, PMM_FRAME_SIZE);
  ata_read_sector(node->entry_lba, buff);
  fs_entry_t *disk_entry = buff + node->entry_offset;
  disk_entry->size += s;
  ata_write_sector(node->entry_lba, buff);

  if (!node->entry_lba)
    memcpy(buff, fs_superblock(), sizeof(fs_superblock_t));

  memcpy(disk_entry, node, sizeof(fs_entry_t));

  pmm_free(buff, 1);
  return 0;
}
