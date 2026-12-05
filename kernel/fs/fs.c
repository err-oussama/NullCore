#include "types.h"
#include <ata.h>
#include <fs.h>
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
  superblock->root.entry_lba = 0;
  superblock->root.entry_offset = (void *)&fs.sb.root - (void *)&fs.sb;
  superblock->data_start = superblock->root.entry.index_lba + 1;

  fs.bitmap = buff + fs.disk.sector_size;
  for (uint32 i = 0; i < superblock->data_start; i++)
    fs_mark_used(i);

  ata_write_sectors(0, superblock->data_start, buff);
  pmm_free(buff, frame_count);

  // TODO: remove this later
  uint8 *sector = pmm_alloc(1);
  if (!sector)
    return;

  ata_read_sector(0, sector);
  memcpy(sector, &fs.sb, sizeof(fs.sb));
  fs_bitmap_load();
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
  memcpy(sector, &fs.sb, sizeof(fs.sb));
  if (fs.sb.sector_count != fs.disk.sector_count ||
      fs.sb.sector_size != fs.disk.sector_size) {
    fs_format();
    return;
  }
  for (uint32 i = 0; i < FS_MAGIC_LEN; i++) {
    if (fs.sb.magic[i] != FS_MAGIC[i]) {
      fs_format();
      return;
    }
  }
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
  if (!buff) {
    kprintf("pmm_alloc: failed ");
    return;
  }
  bezero(buff, PMM_FRAME_SIZE);
  ata_write_sector(entry->index_lba, buff);
  pmm_free(buff, 1);
}

void fs_entry_new(int8 *path, int8 *name, uint8 type) {

  if (!fs.sb.root.entry.index_lba)
    return;
  fs_node_t node;

  if (fs_entry_find(path, &node))
    return;
  fs_entry_t entry;

  fs_init_entry(&entry, name, type);
  if (!entry.index_lba)
    return;
  fs_write(&node, node.entry.size, &entry, sizeof(fs_entry_t));
}

void fs_ls(int8 *path) {
  fs_node_t node;

  if (fs_entry_find(path, &node)) {
    kprintf("no path: %q\n", path);
    return;
  }

  fs_node_dump(&node);
  fs_entry_t *buffer = pmm_alloc(1);
  uint32 buff_len = PMM_FRAME_SIZE;

  kprintf("-> %s: ", path);
  uint32 entry_count = buff_len / sizeof(fs_entry_t);
  uint32 offset = 0;
  while (offset < node.entry.size) {
    fs_read_h(node.entry.index_lba, offset, buffer, PMM_FRAME_SIZE);
    for (uint32 i = 0; i < entry_count && offset < node.entry.size; i++) {
      kprintf("%q ", buffer[i].name);
      offset += sizeof(fs_entry_t);
    }
  }
  kprintf("\n");
  pmm_free(buffer, 1);
  return;
}

void fs_delete_node(fs_node_t *node) {

  uint32 index_lba = node->entry.index_lba;
  fs_index_t *index = pmm_alloc(1);
  if (!index)
    return;

  do {
    ata_read_sector(index_lba, index);
    for (uint32 extent_i = 0; extent_i < FS_EXTENTS_MAX; extent_i++) {
      fs_extent_t *extent = &index->extents[extent_i];
      uint32 start = extent->start;
      uint32 end = extent->start + extent->count;
      for (uint32 sec = start; sec < end; sec++) {
        fs_mark_free(sec);
        kprintf("free %u\n", sec);
      }
    }
    index_lba = index->next;
  } while (index_lba);

  char *buff = (char *)index;
  ata_read_sector(node->entry_lba, index);
  bezero(buff + node->entry_offset, sizeof(fs_entry_t));
  ata_write_sector(node->entry_lba, index);
  pmm_free(index, 1);
  fs_bitmap_flush();
}

void fs_dir_iterate(fs_node_t *node, int(f)(fs_node_t *)) {
  uint32 index_lba = node->entry.index_lba;
  fs_index_t *index = pmm_alloc(1);
  if (!index)
    return;

  fs_entry_t *entries = pmm_alloc(1);
  if (!entries)
    return;
  bezero(entries, PMM_FRAME_SIZE);
  fs_node_t n;

  uint32 offset = 0;
  do {
    ata_read_sector(index_lba, index);
    for (uint32 extent_i = 0; extent_i < FS_EXTENTS_MAX; extent_i++) {
      fs_extent_t *extent = &index->extents[extent_i];
      uint32 start = extent->start;
      uint32 end = extent->start + extent->count;
      for (uint32 sec = start; sec < end; sec++) {
        ata_read_sector(sec, entries);
        for (uint32 entry_i = 0;
             entry_i < FS_ENTRY_MAX && offset < node->entry.size; entry_i++) {
          if (entries[entry_i].index_lba) {
            memcpy(&entries[entry_i], &n.entry, sizeof(fs_entry_t));
            n.entry_lba = sec;
            n.entry_offset = offset % fs_sector_size();
            if (f(&n))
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
}

int p(fs_node_t *node) {
  if (node->entry.name[0] == 'g')
    return 1;
  return 0;
}

void fs_entry_delete(int8 *path) {
  fs_node_t node;
  if (fs_entry_find(path, &node)) {
    kprintf("no path: %q\n", path);
    return;
  }
  fs_dir_iterate(&node, p);
}
