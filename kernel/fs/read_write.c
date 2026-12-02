#include <ata.h>
#include <fs.h>
#include <kprint.h>
#include <kstring.h>
#include <pmm.h>

uint32 fs_read_h(uint32 index_lba, uint32 offset, void *buffer, uint32 len) {

  bezero(buffer, len);

  uint32 sector_index = offset / fs_sector_size();
  uint32 count = 0;

  while (count < len) {
    uint32 lba = fs_map_sector(index_lba, sector_index);
    if (!lba)
      return count;
    ata_read_sector(lba, buffer);
    count += fs_sector_size();
    buffer += fs_sector_size();
    sector_index++;
  }
  return count;
}

uint32 fs_read(int8 *path, uint32 offset, void *buffer, uint32 len) {
  fs_node_t node;
  if (fs_find_entry(path, &node))
    return 0;
  if (offset > node.entry.size && !(len % fs_sector_size()))
    return 0;
  return fs_read_h(node.entry.index_lba, offset, buffer, len);
}

void fs_write(fs_node_t *node, uint32 offset, void *data, uint32 len) {
  uint32 sector_index = offset / fs_sector_size();
  uint32 sector_offset = offset % fs_sector_size();
  uint32 lba = fs_map_sector(node->entry.index_lba, sector_index);
  if (!lba)
    return;
  fs_update_sector(node, lba, sector_offset, data, len);
}

uint32 fs_update_sector(fs_node_t *node, uint32 sector, uint16 offset,
                        void *data, uint16 len) {

  void *buff = pmm_alloc(1);
  if (!buff)
    return 1;

  ata_read_sector(sector, buff);
  memcpy(data, buff + offset, len);
  ata_write_sector(sector, buff);

  bezero(buff, PMM_FRAME_SIZE);
  ata_read_sector(node->entry_lba, buff);
  fs_node_t *disk_node = buff + node->entry_offset;
  disk_node->entry.size += len;

  ata_write_sector(node->entry_lba, buff);

  if (!node->entry_lba)
    memcpy(buff, fs_superblock(), sizeof(fs_superblock_t));

  memcpy(disk_node, node, sizeof(fs_node_t));
  pmm_free(buff, 1);

  LOG("address: %x\n", (sector * fs_sector_size()) + offset);
  return 0;
}
