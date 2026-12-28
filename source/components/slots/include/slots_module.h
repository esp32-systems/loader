// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      slots_module.h
//      Purpose :   The slots in flash that hold systems, and starting one
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "common_module.h"

#define SLT_SLOTS       (7)                                                         // 1 to 7. (0 is the launcher.)
#define SLT_SIZE        (0x200000)
#define SLT_DESCRIPTION (256)                                                       // ESP-IDF's, in every program

typedef struct {
    bool isUsed;
    char project[33],version[33];
    uint8_t description[SLT_DESCRIPTION];                                           // Each build's is different.
} SLTPROGRAM;

bool SLTReadFile(char *name,SLTPROGRAM *p);                                         // What is in a file. false : it isn't a program
void SLTReadSlot(int slot,SLTPROGRAM *p);
int SLTFind(const SLTPROGRAM *p);                                                   // The slot it is in, or 0
bool SLTCopy(int slot,char *name,void (*progress)(int percent));
void SLTStart(int slot);                                                            // Only returns if it can't
const char *SLTProblem(void);
