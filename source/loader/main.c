// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   Start the selected system, or choose one if Shift is held
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "loader.h"
#include <string.h>

#define SYSTEMS         "/systems"
#define SELECTED        "/systems/selected.txt"                                     // The name of a file there
#define MOST            (256)
#define SCALE           (3)
#define ROWS            (24)
#define WAIT_MS         (3000)                                                      // The most to wait for a keyboard

static char names[MOST][FS_MAXFILENAMESIZE+1];
static int count = 0,chosen = 0;

static void _Text(int row,const char *s,uint32_t ink,uint32_t paper) {
    for (int column = 0;column < 70;column++) {
        const uint8_t c = (*s != '\0') ? *s++ : ' ';
        for (int x = 0;x < 6;x++) for (int y = 0;y < 8;y++) {
            const bool on = x < 5 && (commonFont[((c < 0x20 || c > 0x7E ? '?' : c) - 0x20) * 5 + x] & (1 << y));
            DSPFillRect(10 + (column * 6 + x) * SCALE,(row * 8 + y) * SCALE + 36,SCALE,SCALE,on ? ink : paper);
        }
    }
    DSPFlush(row * 8 * SCALE + 36,8 * SCALE);
}

static bool _IsShiftDown(void) { return KBDIsUSBKeyDown(0xE1) || KBDIsUSBKeyDown(0xE5); }

static bool _IsMenuWanted(void) {
    while (COMClock() < WAIT_MS) {
        COMUpdate();
        if (_IsShiftDown()) return true;
        if (USBKeyboardsAsked() > 0) { COMUpdate();break; }
    }
    LOG("Shift %d, keyboards %d, at %dms",_IsShiftDown(),USBKeyboardsAsked(),(int)COMClock());
    return _IsShiftDown();
}

static bool _ReadSelected(char *name) {
    const int32_t h = FSOpenMode(SELECTED,FSMODE_READ);
    if (h < 0) return false;
    char line[FS_MAXFILENAMESIZE - 16];
    const int32_t n = FSRead(h,line,sizeof(line) - 1);
    FSClose(h);
    line[n < 0 ? 0 : n] = '\0';
    line[strcspn(line,"\r\n")] = '\0';
    snprintf(name,FS_MAXFILENAMESIZE + 1,SYSTEMS "/%s",line);
    return line[0] != '\0';
}

static void _Select(const char *name) {
    const int32_t h = FSOpenMode(SELECTED,FSMODE_WRITE | FSMODE_CREATE);
    if (h >= 0) { FSWrite(h,(void *)name,strlen(name));FSClose(h); }
}

static void _Progress(int percent) {
    char line[32];
    snprintf(line,sizeof(line),"Copying : %d%%",percent);
    _Text(ROWS + 2,line,0xFFFF00,0);
}

static void _Start(char *name,bool isShown) {
    static SLTPROGRAM p,q;
    if (!SLTReadFile(name,&p)) return;
    int slot = SLTFind(&p);
    LOG("%s : %s %s, in slot %d, at %dms",name,p.project,p.version,slot,(int)COMClock());
    if (slot == 0) {
        if (!isShown) DSPInitialise();
        for (slot = 1;slot < SLT_SLOTS;slot++) { SLTReadSlot(slot,&q);if (!q.isUsed) break; }
        if (!SLTCopy(slot,name,_Progress)) return;
    }
    SLTStart(slot);
}

static void _ReadNames(void) {
    const int32_t h = FSOpenDirectory(SYSTEMS);
    FSOBJECTINFO info;
    count = 0;
    while (h >= 0 && count < MOST && FSReadDirectory(h,&info) == 0) {
        const char *dot = strrchr(info.name,'.');
        if (!info.isDirectory && info.name[0] != '.' && dot != NULL && strcasecmp(dot,".bin") == 0) strcpy(names[count++],info.name);
    }
    if (h >= 0) FSCloseDirectory(h);
    qsort(names,count,sizeof(names[0]),(int (*)(const void *,const void *))strcasecmp);
}

static void _Draw(void) {
    _Text(0,"Loader : choose a system",0xFFFF00,0);
    const int top = (chosen >= ROWS) ? chosen - ROWS + 1 : 0;
    for (int i = 0;i < ROWS;i++) _Text(i + 2,(top + i < count) ? names[top + i] : "",(top + i == chosen) ? 0 : 0xFFFFFF,(top + i == chosen) ? 0xFFFFFF : 0);
}

int MAINPROGRAM(void) {
    char name[FS_MAXFILENAMESIZE+1];
    LOG("The launcher, at %dms",(int)COMClock());
    STGInitialise();
    KBDInitialise();
    LOG("Storage and USB started, at %dms",(int)COMClock());
    if (!_IsMenuWanted() && _ReadSelected(name)) _Start(name,false);
    DSPInitialise();
    _ReadNames();
    _Draw();
    if (SLTProblem()[0] != '\0') _Text(ROWS + 2,SLTProblem(),0xFF8080,0);
    while (COMAppRunning()) {
        COMUpdate();
        CTLUpdate();
        const uint8_t key = KBDIsKeyAvailable() ? KBDGetKey() : 0;
        const int was = chosen;
        if (key == KBD_RETURN && count > 0) {
            _Select(names[chosen]);
            snprintf(name,sizeof(name),SYSTEMS "/%.100s",names[chosen]);
            _Start(name,true);
            _Text(ROWS + 2,SLTProblem(),0xFF8080,0);
        }
        if (key == ' ' && count > 0) chosen = (chosen + 1) % count;                 // (Arrows come with the real menu.)
        if (chosen != was) _Draw();
    }
    return 0;
}
