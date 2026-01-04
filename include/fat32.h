#ifndef FAT32_H
#define FAT32_H

#include "types.h"

#define FAT32_ATTR_READ_ONLY    0x01
#define FAT32_ATTR_HIDDEN       0x02
#define FAT32_ATTR_SYSTEM       0x04
#define FAT32_ATTR_VOLUME_ID    0x08
#define FAT32_ATTR_DIRECTORY    0x10
#define FAT32_ATTR_ARCHIVE      0x20
#define FAT32_ATTR_LFN          0x0F

#define FAT32_EOC               0x0FFFFFF8
#define FAT32_FREE              0x00000000
#define FAT32_BAD               0x0FFFFFF7

struct fat32_bpb {
    u8 jmp[3];
    char oem[8];
    u16 bytes_per_sector;
    u8 sectors_per_cluster;
    u16 reserved_sectors;
    u8 fat_count;
    u16 root_entry_count;
    u16 total_sectors_16;
    u8 media_type;
    u16 fat_size_16;
    u16 sectors_per_track;
    u16 head_count;
    u32 hidden_sectors;
    u32 total_sectors_32;
    u32 fat_size_32;
    u16 ext_flags;
    u16 version;
    u32 root_cluster;
    u16 fsinfo_sector;
    u16 backup_boot;
    u8 reserved[12];
    u8 drive_number;
    u8 reserved1;
    u8 boot_sig;
    u32 volume_id;
    char volume_label[11];
    char fs_type[8];
} PACKED;

struct fat32_dir_entry {
    char name[11];
    u8 attr;
    u8 nt_reserved;
    u8 create_time_tenth;
    u16 create_time;
    u16 create_date;
    u16 access_date;
    u16 cluster_hi;
    u16 modify_time;
    u16 modify_date;
    u16 cluster_lo;
    u32 file_size;
} PACKED;

struct fat32_lfn_entry {
    u8 order;
    u16 name1[5];
    u8 attr;
    u8 type;
    u8 checksum;
    u16 name2[6];
    u16 cluster;
    u16 name3[2];
} PACKED;

struct fat32_fs {
    int drive;
    u32 partition_lba;
    u32 fat_lba;
    u32 data_lba;
    u32 root_cluster;
    u32 sectors_per_cluster;
    u32 fat_size;
    u32 bytes_per_sector;
    u32 total_clusters;
    u8 cluster_buffer[4096];
    u32 cached_cluster;
    u32 fat_cache[128];
    u32 fat_cache_sector;
    bool mounted;
};

struct fat32_file {
    struct fat32_fs *fs;
    u32 start_cluster;
    u32 current_cluster;
    u32 size;
    u32 position;
    u8 attr;
    char name[256];
};

struct fat32_dir {
    struct fat32_fs *fs;
    u32 cluster;
    u32 entry_index;
};

int fat32_mount(struct fat32_fs *fs, int drive, u32 partition_lba);
void fat32_unmount(struct fat32_fs *fs);
int fat32_format(int drive, u32 partition_lba, u32 partition_size, const char *label);

int fat32_open(struct fat32_fs *fs, const char *path, struct fat32_file *file);
int fat32_read(struct fat32_file *file, void *buffer, size_t size);
int fat32_write(struct fat32_file *file, const void *buffer, size_t size);
int fat32_close(struct fat32_file *file);
int fat32_create(struct fat32_fs *fs, const char *path, u8 attr);
int fat32_delete(struct fat32_fs *fs, const char *path);

int fat32_opendir(struct fat32_fs *fs, const char *path, struct fat32_dir *dir);
int fat32_readdir(struct fat32_dir *dir, struct fat32_file *file);
int fat32_mkdir(struct fat32_fs *fs, const char *path);

u32 fat32_get_free_space(struct fat32_fs *fs);
u32 fat32_get_total_space(struct fat32_fs *fs);

#endif
