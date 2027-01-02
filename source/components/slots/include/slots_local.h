// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      slots_local.h
//      Purpose :   What slots.c and upgrade.c share
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "esp_partition.h"

#define SLT_BLOCK       (0x10000)                                                   // The flash is erased in these
#define SLT_TABLE_AT    (0x8000)                                                    // In the flash, and a released file

bool SLTFail(const char *why);                                                      // Always false
const esp_partition_t *SLTPartition(int slot);
void SLTWantMenu(void);                                                             // After the next restart
