// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      slots.c
//      Purpose :   The slots in flash that hold systems, and starting one
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

//      A program can be the file that is released, which has a bootloader and a partition table in front, or the program alone.
//      The first part of it is written last, so a slot that wasn't finished isn't taken for a program.
//

#include <string.h>
#include "slots_module.h"
#include "storage_module.h"
#include "esp_partition.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "soc/soc.h"
#include "soc/lp_system_reg.h"

#define BLOCK           (0x10000)                                                   // The flash is erased in these
#define TABLE_AT        (0x8000)                                                    // In a released file
#define PROGRAM_AT      (0x10000)
#define DESCRIPTION_AT  (32)
//
//      A register that a restart doesn't change. These are in every system's keyboard.c too.
//
#define LAUNCHER_REG    LP_SYSTEM_REG_LP_STORE0_REG
#define LAUNCHER_HERE   (0x4C44484D)
#define LAUNCHER_MENU   (0x4C444D55)

static const char *problem = "";
const char *SLTProblem(void) { return problem; }

static bool _Fail(const char *why) { problem = why;return false; }

static const esp_partition_t *_Partition(int slot) {
    return esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_MIN + slot - 1,NULL);
}

static bool _Describe(const uint8_t *start,SLTPROGRAM *p) {
    const esp_app_desc_t *d = (const esp_app_desc_t *)(start + DESCRIPTION_AT);
    memset(p,0,sizeof(*p));
    if (start[0] != 0xE9 || d->magic_word != ESP_APP_DESC_MAGIC_WORD) return false;
    p->isUsed = true;
    memcpy(p->project,d->project_name,32);memcpy(p->version,d->version,32);
    return true;
}

//
//      Where the program starts in a file, or -1.
//
static int32_t _Offset(int32_t h) {
    uint8_t b[2] = { 0,0 };
    if (FSRead(h,b,1) != 1) return -1;
    if (b[0] == 0xE9) return 0;
    if (FSSeek(h,TABLE_AT) < 0 || FSRead(h,b,2) != 2) return -1;
    return (b[0] == 0xAA && b[1] == 0x50) ? PROGRAM_AT : -1;
}

bool SLTReadFile(char *name,SLTPROGRAM *p) {
    static uint32_t start[(DESCRIPTION_AT + SLT_DESCRIPTION) / 4];
    const int32_t h = FSOpenMode(name,FSMODE_READ);
    if (h < 0) return _Fail("It can't be read");
    const int32_t offset = _Offset(h);
    const bool ok = offset >= 0 && FSSeek(h,offset) >= 0 && FSRead(h,start,sizeof(start)) == sizeof(start) && _Describe((uint8_t *)start,p);
    if (ok) p->size = FSSize(h) - offset;
    FSClose(h);
    return ok ? true : _Fail("It isn't a program for this board");
}

void SLTReadSlot(int slot,SLTPROGRAM *p) {
    static uint32_t start[(DESCRIPTION_AT + SLT_DESCRIPTION) / 4];
    const esp_partition_t *partition = _Partition(slot);
    memset(p,0,sizeof(*p));
    if (partition != NULL && esp_partition_read(partition,0,start,sizeof(start)) == ESP_OK) _Describe((uint8_t *)start,p);
}

bool SLTCopy(int slot,char *name,void (*progress)(int percent)) {
    const esp_partition_t *partition = _Partition(slot);
    if (partition == NULL) return _Fail("There is no such slot");
    const int32_t h = FSOpenMode(name,FSMODE_READ);
    if (h < 0) return _Fail("It can't be read");
    const int32_t offset = _Offset(h),size = FSSize(h) - offset;
    uint8_t *block = heap_caps_malloc(BLOCK,MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA),*first = malloc(BLOCK);
    bool ok = true;
    uint64_t erasing = 0,reading = 0,writing = 0;
    if (offset < 0) ok = _Fail("It isn't a program for this board");
    else if (size > (int32_t)partition->size) ok = _Fail("It is too big for a slot");
    else if (block == NULL || first == NULL) ok = _Fail("There is no memory for it");
    else if (FSSeek(h,offset) < 0) ok = _Fail("It can't be read");
    for (int32_t at = 0;ok && at < size;at += BLOCK) {
        const int32_t n = (size - at < BLOCK) ? size - at : BLOCK;
        const uint64_t t0 = COMClockMicroseconds();
        if (FSRead(h,block,n) != n) { ok = _Fail("It can't be read");break; }
        const uint64_t t1 = COMClockMicroseconds();
        if (esp_partition_erase_range(partition,at,BLOCK) != ESP_OK) { ok = _Fail("The flash can't be erased");break; }
        const uint64_t t2 = COMClockMicroseconds();
        if (at == 0) memcpy(first,block,BLOCK);
        else if (esp_partition_write(partition,at,block,(n + 15) & ~15) != ESP_OK) { ok = _Fail("The flash can't be written");break; }
        writing += COMClockMicroseconds() - t2;erasing += t2 - t1;reading += t1 - t0;
        if (progress != NULL) progress((int)((int64_t)(at + n) * 100 / size));
    }
    if (ok) {
        memcpy(block,first,BLOCK);
        if (esp_partition_write(partition,0,block,(size < BLOCK) ? (size + 15) & ~15 : BLOCK) != ESP_OK) ok = _Fail("The flash can't be written");
    }
    FSClose(h);free(block);free(first);
    LOG("%s : %d bytes to slot %d : read %dms, erase %dms, write %dms",name,(int)size,slot,(int)(reading / 1000),(int)(erasing / 1000),(int)(writing / 1000));
    return ok;
}

bool SLTIsMenuWanted(void) {
    const uint32_t was = REG_READ(LAUNCHER_REG);
    const bool isWanted = was == LAUNCHER_MENU;
    LOG("The register was %08X",(unsigned)was);
    REG_WRITE(LAUNCHER_REG,0);
    return isWanted;
}

void SLTStart(int slot) {
    const uint32_t from = COMClock();
    const esp_err_t e = esp_ota_set_boot_partition(_Partition(slot));               // (It checks the whole program.)
    LOG("Slot %d : %s, checked in %dms, at %dms",slot,esp_err_to_name(e),(int)(COMClock() - from),(int)COMClock());
    if (e != ESP_OK) { _Fail("What is in the slot is damaged");return; }
    REG_WRITE(LAUNCHER_REG,LAUNCHER_HERE);
    esp_restart();
}

/**
 * @brief      The launcher's own version, which the build puts in it from the tag.
 */
const char *SLTOwnVersion(void) { return esp_app_get_description()->version; }
