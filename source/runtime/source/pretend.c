// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      pretend.c
//      Purpose :   The slots and GitHub, for the PC version, which has neither
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

//
//      A slot is a file, /slots/1.bin to 7.bin in the storage directory. source/scripts/pretend.py makes them, and
//      files for /systems/binaries. What is "fetched" is made here. Nothing is ever started.
//

#include <string.h>
#include "loader.h"

#define HEADER          (80)                                                        // Up to the end of the project's name
#define MAGIC           (0xABCD5432)                                                // ESP-IDF's, at 32 in every program
#define STEPS           (40)                                                        // How long the bars take, at 30ms each

static char problem[64] = "";
const char *SLTProblem(void) { return problem; }
const char *NETProblem(void) { return problem; }
int USBKeyboardsAsked(void) { return 1; }
void USBStopAsking(void) {}
bool SLTIsMenuWanted(void) { return true; }

static bool _Fail(const char *why) { snprintf(problem,sizeof(problem),"%s",why);return false; }

bool SLTReadFile(char *name,SLTPROGRAM *p) {
    uint8_t b[32 + HEADER] = { 0 };
    uint32_t magic;
    memset(p,0,sizeof(*p));
    const int32_t h = FSOpenMode(name,FSMODE_READ);
    if (h < 0) return _Fail("It can't be read");
    for (int start = 0;start <= 0x10000 && !p->isUsed;start += 0x10000) {           // A released file's program is at 64K
        if (FSSeek(h,start) < 0 || FSRead(h,b,sizeof(b)) != sizeof(b)) break;
        memcpy(&magic,b + 32,4);
        if (b[0] != 0xE9 || magic != MAGIC) continue;
        p->isUsed = true;p->size = FSSize(h) - start;
        memcpy(p->version,b + 48,32);memcpy(p->project,b + 80,32);
    }
    FSClose(h);
    return p->isUsed ? true : _Fail("It isn't a program for this board");
}

static char *_Slot(int slot) { static char name[32];snprintf(name,sizeof(name),"/slots/%d.bin",slot);return name; }
void SLTReadSlot(int slot,SLTPROGRAM *p) { SLTReadFile(_Slot(slot),p);problem[0] = '\0'; }

static void _Wait(void (*progress)(int percent)) {
    for (int i = 0;i <= STEPS;i++) { if (progress != NULL) progress(i * 100 / STEPS);COMUpdate();COMWait(30); }
}

static bool _Make(char *name,const char *project,const char *version) {
    uint8_t b[32 + HEADER] = { 0xE9 };
    const uint32_t magic = MAGIC;
    memcpy(b + 32,&magic,4);
    snprintf((char *)b + 48,32,"%s",version);snprintf((char *)b + 80,32,"%s",project);
    const int32_t h = FSOpenMode(name,FSMODE_WRITE | FSMODE_CREATE);
    if (h < 0) return _Fail("It can't be written");
    FSWrite(h,b,sizeof(b));FSClose(h);
    return true;
}

bool SLTCopy(int slot,char *name,void (*progress)(int percent)) {
    SLTPROGRAM p;
    if (!SLTReadFile(name,&p)) return false;
    _Wait(progress);
    FSCreateDirectory("/slots");
    return _Make(_Slot(slot),p.project,p.version);
}

void SLTStart(int slot) { snprintf(problem,sizeof(problem),"Slot %d would start now",slot); }

bool NETLatest(const char *url,char *version,int size) { COMWait(100);snprintf(version,size,"v1.0");return true; }

bool NETDownload(const char *url,char *name,void (*progress)(int percent)) {
    char project[40];
    const char *file = strrchr(name,'/');
    snprintf(project,sizeof(project),"%s",file == NULL ? name : file + 1);
    char *end = strstr(project,"-board.bin");
    if (end != NULL) *end = '\0';
    _Wait(progress);
    return _Make(name,project,"v1.0");
}
const char *SLTOwnVersion(void) { return "on the PC"; }

bool SLTIsInSlot(void) { return false; }
int SLTRunningSlot(void) { return 0; }
void SLTStopUSB(void) {}
bool SLTCanUpgrade(char *name) { return true; }
bool SLTSave(int slot,char *name,void (*progress)(int percent)) {
    SLTPROGRAM p;
    SLTReadSlot(slot,&p);_Wait(progress);
    return _Make(name,p.project,p.version);
}
void SLTEmpty(int slot) { FSDelete(_Slot(slot)); }
void SLTInstall(void (*progress)(int percent)) {}
bool SLTIsProven(void) { return false; }
void SLTProve(void) {}
