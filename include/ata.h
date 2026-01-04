#ifndef ATA_H
#define ATA_H

#include "types.h"

#define ATA_PRIMARY_IO      0x1F0
#define ATA_PRIMARY_CTRL    0x3F6
#define ATA_SECONDARY_IO    0x170
#define ATA_SECONDARY_CTRL  0x376

#define ATA_MASTER          0x00
#define ATA_SLAVE           0x10

#define ATA_REG_DATA        0
#define ATA_REG_ERROR       1
#define ATA_REG_SECCOUNT    2
#define ATA_REG_LBA_LO      3
#define ATA_REG_LBA_MID     4
#define ATA_REG_LBA_HI      5
#define ATA_REG_DRIVE       6
#define ATA_REG_CMD         7
#define ATA_REG_STATUS      7

#define ATA_CMD_READ_PIO    0x20
#define ATA_CMD_WRITE_PIO   0x30
#define ATA_CMD_IDENTIFY    0xEC

#define ATA_SR_BSY          0x80
#define ATA_SR_DRDY         0x40
#define ATA_SR_DRQ          0x08
#define ATA_SR_ERR          0x01

#define SECTOR_SIZE         512

struct ata_drive {
    u16 base;
    u16 ctrl;
    u8 slave;
    bool present;
    u32 size;
    char model[41];
};

void ata_init(void);
int ata_read_sectors(int drive, u32 lba, u8 count, void *buffer);
int ata_write_sectors(int drive, u32 lba, u8 count, const void *buffer);
struct ata_drive *ata_get_drive(int drive);
int ata_get_drive_count(void);

#endif
