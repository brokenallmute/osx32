#include "ata.h"
#include "io.h"
#include "string.h"
#include "vga.h"

static struct ata_drive drives[4];
static int drive_count = 0;

static void ata_wait_bsy(u16 base) {
    while (inb(base + ATA_REG_STATUS) & ATA_SR_BSY);
}

static void ata_wait_drq(u16 base) {
    while (!(inb(base + ATA_REG_STATUS) & ATA_SR_DRQ));
}

/* 

    UNUSED 

static int ata_wait_ready(u16 base) {
    for (int i = 0; i < 100000; i++) {
        u8 status = inb(base + ATA_REG_STATUS);
        if (status & ATA_SR_ERR) return -1;
        if (!(status & ATA_SR_BSY) && (status & ATA_SR_DRDY)) return 0;
    }
    return -1;
}

*/

static void ata_soft_reset(u16 ctrl) {
    outb(ctrl, 0x04);
    io_wait();
    outb(ctrl, 0x00);
}

static bool ata_identify(struct ata_drive *drive) {
    u16 base = drive->base;
    
    outb(base + ATA_REG_DRIVE, 0xA0 | drive->slave);
    io_wait();
    
    outb(base + ATA_REG_SECCOUNT, 0);
    outb(base + ATA_REG_LBA_LO, 0);
    outb(base + ATA_REG_LBA_MID, 0);
    outb(base + ATA_REG_LBA_HI, 0);
    outb(base + ATA_REG_CMD, ATA_CMD_IDENTIFY);
    io_wait();
    
    u8 status = inb(base + ATA_REG_STATUS);
    if (status == 0) return false;
    
    ata_wait_bsy(base);
    
    if (inb(base + ATA_REG_LBA_MID) || inb(base + ATA_REG_LBA_HI))
        return false;
    
    while (1) {
        status = inb(base + ATA_REG_STATUS);
        if (status & ATA_SR_ERR) return false;
        if (status & ATA_SR_DRQ) break;
    }
    
    u16 data[256];
    insw(base + ATA_REG_DATA, data, 256);
    
    drive->size = ((u32)data[61] << 16) | data[60];
    
    for (int i = 0; i < 20; i++) {
        drive->model[i * 2] = data[27 + i] >> 8;
        drive->model[i * 2 + 1] = data[27 + i] & 0xFF;
    }
    drive->model[40] = 0;
    
    char *end = drive->model + 39;
    while (end > drive->model && *end == ' ') *end-- = 0;
    
    drive->present = true;
    return true;
}

void ata_init(void) {
    u16 bases[] = { ATA_PRIMARY_IO, ATA_SECONDARY_IO };
    u16 ctrls[] = { ATA_PRIMARY_CTRL, ATA_SECONDARY_CTRL };
    
    drive_count = 0;
    
    for (int i = 0; i < 2; i++) {
        ata_soft_reset(ctrls[i]);
        
        for (int j = 0; j < 2; j++) {
            struct ata_drive *d = &drives[drive_count];
            d->base = bases[i];
            d->ctrl = ctrls[i];
            d->slave = j ? ATA_SLAVE : ATA_MASTER;
            d->present = false;
            
            if (ata_identify(d)) {
                vga_printf("ATA%d: %s (%u MB)\n", drive_count, 
                    d->model, d->size / 2048);
                drive_count++;
            }
        }
    }
}

int ata_read_sectors(int drive, u32 lba, u8 count, void *buffer) {
    if (drive < 0 || drive >= drive_count || !drives[drive].present)
        return -1;
    
    if (count == 0 || lba + count > drives[drive].size)
        return -1;
    
    struct ata_drive *d = &drives[drive];
    u16 base = d->base;
    
    ata_wait_bsy(base);
    
    outb(base + ATA_REG_DRIVE, 0xE0 | d->slave | ((lba >> 24) & 0x0F));
    outb(base + ATA_REG_SECCOUNT, count);
    outb(base + ATA_REG_LBA_LO, lba & 0xFF);
    outb(base + ATA_REG_LBA_MID, (lba >> 8) & 0xFF);
    outb(base + ATA_REG_LBA_HI, (lba >> 16) & 0xFF);
    outb(base + ATA_REG_CMD, ATA_CMD_READ_PIO);
    
    u16 *buf = buffer;
    for (int i = 0; i < count; i++) {
        ata_wait_bsy(base);
        if (inb(base + ATA_REG_STATUS) & ATA_SR_ERR)
            return -1;
        ata_wait_drq(base);
        insw(base + ATA_REG_DATA, buf, 256);
        buf += 256;
    }
    
    return count;
}

int ata_write_sectors(int drive, u32 lba, u8 count, const void *buffer) {
    if (drive < 0 || drive >= drive_count || !drives[drive].present)
        return -1;
    
    if (count == 0 || lba + count > drives[drive].size)
        return -1;
    
    struct ata_drive *d = &drives[drive];
    u16 base = d->base;
    
    ata_wait_bsy(base);
    
    outb(base + ATA_REG_DRIVE, 0xE0 | d->slave | ((lba >> 24) & 0x0F));
    outb(base + ATA_REG_SECCOUNT, count);
    outb(base + ATA_REG_LBA_LO, lba & 0xFF);
    outb(base + ATA_REG_LBA_MID, (lba >> 8) & 0xFF);
    outb(base + ATA_REG_LBA_HI, (lba >> 16) & 0xFF);
    outb(base + ATA_REG_CMD, ATA_CMD_WRITE_PIO);
    
    const u16 *buf = buffer;
    for (int i = 0; i < count; i++) {
        ata_wait_bsy(base);
        if (inb(base + ATA_REG_STATUS) & ATA_SR_ERR)
            return -1;
        ata_wait_drq(base);
        outsw(base + ATA_REG_DATA, buf, 256);
        buf += 256;
    }
    
    outb(base + ATA_REG_CMD, 0xE7);
    ata_wait_bsy(base);
    
    return count;
}

struct ata_drive *ata_get_drive(int drive) {
    if (drive >= 0 && drive < drive_count)
        return &drives[drive];
    return NULL;
}

int ata_get_drive_count(void) {
    return drive_count;
}
