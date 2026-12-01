#include <ata.h>
#include <fs.h>
#include <kprint.h>
#include <pmm.h>

void fs_mark_used(uint32 lba) {
  fs_fs()->bitmap[lba / 8] |= (0x1 << (lba % 8));
}
static void fs_mark_free(uint32 lba) {
  fs_fs()->bitmap[lba / 8] &= ~(0x1 << (lba % 8));
}
static uint8 fs_is_used(uint32 lba) {
  return (fs_fs()->bitmap[lba / 8] >> (lba % 8)) & 1;
}

static void fs_free_extent(fs_extent_t *extent) {
  for (uint32 i = 0; i < extent->count; i++)
    fs_mark_free(extent->start + i);
}

void fs_alloc_extent(fs_extent_t *extent) {
  extent->start = 0;
  uint32 best_count = 0;
  uint32 count = 0;
  uint32 start = 0;
  for (uint32 sec = fs_fs()->sb.data_start;
       sec < fs_fs()->disk.sector_count && count < extent->count; sec++) {

    if (fs_is_used(sec))
      continue;

    count = 0;
    start = sec;
    while (sec < fs_fs()->disk.sector_count && !fs_is_used(sec) &&
           count < extent->count) {
      count++;
      sec++;
    }

    if (count > best_count) {
      best_count = count;
      extent->start = start;
    }

    if (count >= extent->count)
      break;
  }
  extent->count = best_count;
  for (uint32 i = 0; i < best_count; i++)
    fs_mark_used(extent->start + i);
}

void fs_bitmap_load() {
  fs_fs()->bitmap_frames = pmm_frame_for(fs_fs()->sb.bitmap_bytes);
  fs_fs()->bitmap = pmm_alloc(fs_fs()->bitmap_frames);
  if (!fs_fs()->bitmap)
    kprintf("FS bitmap allocation faild\n");
  ata_read_sectors(fs_fs()->sb.bitmap_start, fs_fs()->sb.bitmap_sectors,
                   fs_fs()->bitmap);
}

void fs_bitmap_flush() {
  ata_write_sectors(fs_fs()->sb.bitmap_start, fs_fs()->sb.bitmap_sectors,
                    fs_fs()->bitmap);
}
