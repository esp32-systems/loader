// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      upgrade.c
//      Purpose :   The launcher putting a newer one in place of itself
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

//
//      A program can't write over itself in the flash. So the new launcher is put in a slot and started there, and it copies
//      itself to the launcher's own place. There is always one that works, whenever the power goes off :
//
//      - First it starts as it always does, and runs for a while. If it stops before it says that it works, the bootloader goes
//        back to the old one at the next restart.
//      - Then it starts again, and copies itself. Now it is the one in the slot that starts, each time, until the copy has been
//        checked.
//
//      So a launcher that finds itself in a slot always does this, even if it was put there by hand.
//      The bootloader and the slots' table aren't changed. If a new launcher has another table, it has to be put on over USB.
//

#include <string.h>
#include "slots_module.h"
#include "slots_local.h"
#include "storage_module.h"
#include "esp_partition.h"
#include "esp_ota_ops.h"
#include "esp_flash.h"
#include "esp_image_format.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_err.h"
#include "soc/soc.h"
#include "esp_private/periph_ctrl.h"
#include "hal/usb_utmi_ll.h"

#define TABLE_SIZE      (0xC00)
#define TRIES           (3)

static const esp_partition_t *_Own(void) { return esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_FACTORY,NULL); }

bool SLTIsInSlot(void) { return esp_ota_get_running_partition()->subtype != ESP_PARTITION_SUBTYPE_APP_FACTORY; }

bool SLTCanUpgrade(char *name) {
    SLTPROGRAM p;
    if (!SLTReadFile(name,&p)) return false;
    if (strcmp(p.project,SLT_LAUNCHER) != 0) return SLTFail("It isn't a launcher");
    if (_Own() == NULL || p.size > _Own()->size) return SLTFail("The new launcher is too big");
    uint8_t *tables = malloc(TABLE_SIZE * 2);
    if (tables == NULL) return SLTFail("There is no memory for it");
    const int32_t h = FSOpenMode(name,FSMODE_READ);
    const bool isRead = h >= 0 && FSSeek(h,SLT_TABLE_AT) >= 0 && FSRead(h,tables,TABLE_SIZE) == TABLE_SIZE &&
                                                        esp_flash_read(NULL,tables + TABLE_SIZE,SLT_TABLE_AT,TABLE_SIZE) == ESP_OK;
    if (h >= 0) FSClose(h);
    const bool isSame = isRead && memcmp(tables,tables + TABLE_SIZE,TABLE_SIZE) == 0;
    free(tables);
    return isSame ? true : SLTFail("The new launcher has to go on by USB");
}

bool SLTSave(int slot,char *name,void (*progress)(int percent)) {
    const esp_partition_t *from = SLTPartition(slot);
    uint8_t *block = heap_caps_malloc(SLT_BLOCK,MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    const int32_t h = (from != NULL && block != NULL) ? FSOpenMode(name,FSMODE_WRITE | FSMODE_CREATE) : -1;
    bool ok = h >= 0;
    for (uint32_t at = 0;ok && at < from->size;at += SLT_BLOCK) {
        ok = esp_partition_read(from,at,block,SLT_BLOCK) == ESP_OK && FSWrite(h,block,SLT_BLOCK) == SLT_BLOCK;
        if (progress != NULL) progress((int)((uint64_t)(at + SLT_BLOCK) * 100 / from->size));
    }
    if (h >= 0 && FSClose(h) < 0) ok = false;
    free(block);
    return ok ? true : SLTFail("The SD card can't be written");
}

void SLTEmpty(int slot) { if (SLTPartition(slot) != NULL) esp_partition_erase_range(SLTPartition(slot),0,SLT_BLOCK); }

int SLTRunningSlot(void) { return SLTIsInSlot() ? esp_ota_get_running_partition()->subtype - ESP_PARTITION_SUBTYPE_APP_OTA_MIN + 1 : 0; }

static bool _Step(const char *what,esp_err_t e) {
    if (e != ESP_OK) LOG("Replacing the launcher, %s : %s",what,esp_err_to_name(e));
    return e == ESP_OK;
}

//
//      Each block is read back, and compared with a second reading of what it is from : once, some of it was wrong, as if the
//      USB had written over it in memory. blocks is two of them.
//
static bool _CopyTo(const esp_partition_t *to,const esp_partition_t *from,uint32_t size,uint8_t *blocks,void (*progress)(int percent)) {
    uint8_t *check = blocks + SLT_BLOCK;
    for (uint32_t at = 0;at < size;at += SLT_BLOCK) {
        bool isRight = false;
        for (int i = 0;i < TRIES && !isRight;i++) {
            if (!_Step("read",esp_partition_read(from,at,blocks,SLT_BLOCK))) return false;
            if (!_Step("erase",esp_partition_erase_range(to,at,SLT_BLOCK))) return false;
            if (!_Step("write",esp_partition_write(to,at,blocks,SLT_BLOCK))) return false;
            if (!_Step("read",esp_partition_read(to,at,check,SLT_BLOCK))) return false;
            if (!_Step("read",esp_partition_read(from,at,blocks,SLT_BLOCK))) return false;
            isRight = memcmp(blocks,check,SLT_BLOCK) == 0;
            if (!isRight) LOG("Replacing the launcher : the block at %X was wrong",(unsigned)at);
        }
        if (!isRight) return false;
        const uint32_t done = at + SLT_BLOCK;
        if (progress != NULL) progress(done >= size ? 100 : (int)((uint64_t)done * 100 / size));
    }
    return true;
}

//
//      A restart doesn't stop the USB, and it goes on using the memory of the program before. Here it is never started.
//
void SLTStopUSB(void) {
    PERIPH_RCC_ATOMIC() {
        usb_utmi_ll_enable_bus_clock(true);
        usb_utmi_ll_reset_register();
    }
}

bool SLTIsProven(void) {
    esp_ota_img_states_t state;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(),&state) == ESP_OK && state == ESP_OTA_IMG_VALID;
}

/**
 * @brief      This, which is in a slot, works : start it again, to be copied. It only returns if it can't.
 */
void SLTProve(void) {
    if (!_Step("mark",esp_ota_mark_app_valid_cancel_rollback())) { SLTFail("The launcher couldn't be replaced");return; }
    LOG("The new launcher works");
    esp_restart();
}

/**
 * @brief      Copy this, which is in a slot, to the launcher's place, and start it there. It only returns if it can't : then
 *             it is still this one that starts.
 */
void SLTInstall(void (*progress)(int percent)) {
    const esp_partition_t *from = esp_ota_get_running_partition(),*to = _Own();
    const esp_partition_pos_t where = { .offset = from->address,.size = from->size };
    esp_image_metadata_t image;
    uint8_t *blocks = heap_caps_malloc(SLT_BLOCK * 2,MALLOC_CAP_SPIRAM);
    bool ok = false;
    if (blocks != NULL && to != NULL && _Step("itself",esp_image_verify(ESP_IMAGE_VERIFY,&where,&image)) && image.image_len <= to->size) {
        for (int i = 0;i < TRIES && !ok;i++) {                                      // (Setting it checks the whole of it first.)
            ok = _CopyTo(to,from,image.image_len,blocks,progress) && _Step("check",esp_ota_set_boot_partition(to));
        }
    }
    free(blocks);
    LOG("The launcher in the flash : %s",ok ? "replaced" : "not replaced");
    if (!ok) { SLTFail("The launcher couldn't be replaced");return; }
    SLTWantMenu();
    esp_restart();
}
