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
    uint32_t size;                                                                  // Of a file's program
    char project[33],version[33];
} SLTPROGRAM;

bool SLTReadFile(char *name,SLTPROGRAM *p);                                         // What is in a file. false : it isn't a program
void SLTReadSlot(int slot,SLTPROGRAM *p);
const char *SLTTitle(const SLTPROGRAM *p);

typedef struct { const char *project,*title,*repository; } SLTSYSTEM;
#define SLT_SYSTEMS     (74)
extern const SLTSYSTEM sltSystems[SLT_SYSTEMS];                                     // All that are released

bool SLTCopy(int slot,char *name,void (*progress)(int percent));
bool SLTIsMenuWanted(void);                                                         // Shift Pause was pressed in a system
void SLTStart(int slot);                                                            // Only returns if it can't
const char *SLTProblem(void);
const char *SLTOwnVersion(void);                                                    // The launcher's, such as v1.11
//
//      The launcher replacing itself : see upgrade.c.
//
#define SLT_LAUNCHER    "loader"                                                    // Its project

bool SLTIsInSlot(void);                                                             // This is the new one, in a slot
void SLTStopUSB(void);                                                              // Before it is started
int SLTRunningSlot(void);                                                           // Which, or 0
bool SLTCanUpgrade(char *name);                                                     // Is a file a launcher that can go on
bool SLTSave(int slot,char *name,void (*progress)(int percent));                    // A whole slot, for SLTCopy() to put back
void SLTEmpty(int slot);
bool SLTIsProven(void);                                                             // It has run, and can be copied
void SLTProve(void);                                                                // Only returns if it can't
void SLTInstall(void (*progress)(int percent));                                     // Only returns if it can't
