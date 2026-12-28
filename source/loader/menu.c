// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu.c
//      Purpose :   The two menus : the slots, and what can be put in one
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

//      The first has the slots and what is in them. Return runs one, and it is the one that starts from then on. C goes to the
//      second, which has the programs in /systems. Return there puts one in the slot, over what was in it.
//
//      The slot that starts is kept in /systems/selected.txt.
//

#include "loader.h"
#include "menu.h"
#include "usb_keycodes.h"
#include <strings.h>

#define SYSTEMS         "/systems"
#define SELECTED        "/systems/selected.txt"
#define MOST            (256)
#define SCALE           (3)
#define COLUMNS         (68)
#define LEFT            ((DSP_WIDTH - COLUMNS * 6 * SCALE) / 2)
#define TOP             (24)
#define ROW_HEIGHT      (9 * SCALE)
#define LIST_ROW        (3)
#define LIST_ROWS       (17)
#define HELP_ROW        (22)
#define MESSAGE_ROW     (20)

#define TITLE           (0xFFFF00)
#define TEXT            (0xFFFFFF)
#define FAINT           (0x909090)
#define BAD             (0xFF8080)

typedef struct {
    char file[FS_MAXFILENAMESIZE+1];
    SLTPROGRAM program;
} ENTRY;

static SLTPROGRAM slots[SLT_SLOTS+1];
static ENTRY *entries = NULL;
static int count = 0,entry = 0,slot = 1,selected = 0;
static bool isFiles = false;                                                        // Which menu

// *******************************************************************************************
//
//                                      What is selected
//
// *******************************************************************************************

int MENReadSelected(void) {
    char text[8] = "";
    const int32_t h = STGIsAvailable() ? FSOpenMode(SELECTED,FSMODE_READ) : -1;
    if (h < 0) return 0;
    const int32_t n = FSRead(h,text,sizeof(text) - 1);
    FSClose(h);
    text[n < 0 ? 0 : n] = '\0';
    selected = atoi(text);
    if (selected < 1 || selected > SLT_SLOTS) selected = 0;
    if (selected != 0) slot = selected;
    return selected;
}

static void _WriteSelected(void) {
    char text[8];
    snprintf(text,sizeof(text),"%d\n",slot);
    FSCreateDirectory(SYSTEMS);
    const int32_t h = FSOpenMode(SELECTED,FSMODE_WRITE | FSMODE_CREATE);
    if (h < 0) return;                                                              // (No card. It runs, but isn't kept.)
    FSWrite(h,text,strlen(text));FSClose(h);
}

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

static void _Text(int row,const char *s,uint32_t ink,bool isChosen) {
    const uint32_t paper = isChosen ? ink : 0;
    const int y = TOP + row * ROW_HEIGHT;
    if (isChosen) ink = 0;
    DSPFillRect(LEFT - SCALE * 2,y - SCALE,COLUMNS * 6 * SCALE + SCALE * 4,ROW_HEIGHT,paper);
    for (int column = 0;column < COLUMNS && *s != '\0';column++,s++) {
        const uint8_t *glyph = commonFont + ((*s < 0x20 || *s > 0x7E ? '?' : *s) - 0x20) * 5;
        for (int i = 0;i < 40;i++) {
            if (glyph[i / 8] & (1 << (i & 7))) DSPFillRect(LEFT + (column * 6 + i / 8) * SCALE,y + (i & 7) * SCALE,SCALE,SCALE,ink);
        }
    }
    DSPFlush(y - SCALE,ROW_HEIGHT);
}

static void _Message(const char *s,uint32_t colour) { _Text(MESSAGE_ROW,s,colour,false); }

static void _DrawRow(int n) {
    char line[COLUMNS+1];
    if (!isFiles) {
        const SLTPROGRAM *p = &slots[n + 1];
        if (p->isUsed) snprintf(line,sizeof(line)," %d   %-34.34s %-14.14s%s",n + 1,SLTTitle(p),p->version,(n + 1 == selected) ? "starts" : "");
        else snprintf(line,sizeof(line)," %d   (empty)",n + 1);
        _Text(LIST_ROW + n * 2,line,p->isUsed ? TEXT : FAINT,n + 1 == slot);
        return;
    }
    const int top = (entry >= LIST_ROWS) ? entry - LIST_ROWS + 1 : 0,i = top + n;
    line[0] = '\0';
    bool isGood = true;
    if (i < count) {
        const SLTPROGRAM *p = &entries[i].program;
        isGood = p->isUsed && p->size <= SLT_SIZE;
        if (isGood) snprintf(line,sizeof(line)," %-28.28s %-10.10s %s",SLTTitle(p),p->version,entries[i].file);
        else snprintf(line,sizeof(line)," %-39.39s %s",p->isUsed ? "Too big for a slot" : "Not a program for this board",entries[i].file);
    }
    _Text(LIST_ROW + n,line,isGood ? TEXT : FAINT,i < count && i == entry);
}

static void _Draw(void) {
    char line[COLUMNS+1];
    DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0);
    if (isFiles) snprintf(line,sizeof(line),"Put in slot %d%s%s",slot,slots[slot].isUsed ? ", over " : "",slots[slot].isUsed ? SLTTitle(&slots[slot]) : "");
    else snprintf(line,sizeof(line),"Systems");
    _Text(0,line,TITLE,false);
    for (int i = 0;i < (isFiles ? LIST_ROWS : SLT_SLOTS);i++) _DrawRow(i);
    _Text(HELP_ROW,isFiles ? "Return : put it in the slot     Esc : back to the slots" : "Return : run it     C : change what is in the slot",TITLE,false);
    if (isFiles && count == 0) _Message("There are no programs in " SYSTEMS " on the SD card",BAD);
    DSPFlush(0,DSP_HEIGHT);
}

// *******************************************************************************************
//
//                                      Doing things
//
// *******************************************************************************************

static int _Compare(const void *a,const void *b) {
    const ENTRY *x = a,*y = b;
    if (x->program.isUsed != y->program.isUsed) return x->program.isUsed ? -1 : 1;
    const int c = strcasecmp(SLTTitle(&x->program),SLTTitle(&y->program));
    return c ? c : strcasecmp(x->file,y->file);
}

static void _ShowFiles(void) {
    if (entries == NULL) entries = malloc(sizeof(ENTRY) * MOST);
    if (entries == NULL) return;
    _Message("Reading the SD card",TITLE);
    const int32_t h = STGIsAvailable() ? FSOpenDirectory(SYSTEMS) : -1;
    FSOBJECTINFO info;
    int32_t e;
    count = entry = 0;
    while (h >= 0 && count < MOST && ((e = FSReadDirectory(h,&info)) == 0 || e == FSERR_BADNAME)) {
        const char *dot = strrchr(info.name,'.');
        if (e == 0 && !info.isDirectory && info.name[0] != '.' && dot != NULL && strcasecmp(dot,".bin") == 0) strcpy(entries[count++].file,info.name);
    }
    if (h >= 0) FSCloseDirectory(h);
    for (int i = 0;i < count;i++) {
        char name[FS_MAXFILENAMESIZE * 2];
        snprintf(name,sizeof(name),SYSTEMS "/%s",entries[i].file);
        SLTReadFile(name,&entries[i].program);
    }
    qsort(entries,count,sizeof(ENTRY),_Compare);
    isFiles = true;
    _Draw();
}

static void _Progress(int percent) {
    char line[COLUMNS+1];
    snprintf(line,sizeof(line),"Putting it in slot %d : %d%%",slot,percent);
    _Message(line,TITLE);
}

static void _PutInSlot(void) {
    if (count == 0) return;
    char name[FS_MAXFILENAMESIZE * 2];
    snprintf(name,sizeof(name),SYSTEMS "/%s",entries[entry].file);
    const bool isDone = SLTCopy(slot,name,_Progress);
    SLTReadSlot(slot,&slots[slot]);
    if (isDone) isFiles = false;
    _Draw();
    if (!isDone) _Message(SLTProblem(),BAD);
}

static void _RunSlot(void) {
    if (!slots[slot].isUsed) { _ShowFiles();return; }
    selected = slot;
    _WriteSelected();
    SLTStart(slot);
    _Draw();
    _Message(SLTProblem(),BAD);
}

static void _Move(int by) {
    if (isFiles) {
        if (count == 0) return;
        const int was = entry;
        entry += by;
        if (entry < 0) entry = (by == -1 && was == 0) ? count - 1 : 0;
        if (entry >= count) entry = (by == 1) ? 0 : count - 1;
        for (int i = 0;i < LIST_ROWS;i++) _DrawRow(i);
    } else {
        const int was = slot;
        slot = (slot - 1 + ((by > 0) ? 1 : SLT_SLOTS - 1)) % SLT_SLOTS + 1;
        _DrawRow(was - 1);_DrawRow(slot - 1);
    }
}

static void _Key(uint8_t code) {
    switch (code) {
        case KEY_UP : _Move(-1);break;
        case KEY_DOWN : _Move(1);break;
        case KEY_PAGEUP : _Move(isFiles ? -LIST_ROWS : -1);break;
        case KEY_PAGEDOWN : _Move(isFiles ? LIST_ROWS : 1);break;
        case KEY_ENTER : case KEY_KPENTER : if (isFiles) _PutInSlot(); else _RunSlot();break;
        case KEY_C : if (!isFiles) { _ShowFiles();break; }                          // (In the list it is a letter.)
        default :
            if (code == KEY_ESC && isFiles) { isFiles = false;_Draw(); }
            else if (!isFiles && code >= KEY_1 && code < KEY_1 + SLT_SLOTS) { const int was = slot;slot = code - KEY_1 + 1;_DrawRow(was - 1);_DrawRow(slot - 1); }
            else if (isFiles && code >= KEY_A && code <= KEY_Z) {
                for (int i = 1;i <= count;i++) {
                    const int e = (entry + i) % count;
                    if ((SLTTitle(&entries[e].program)[0] | 0x20) == code - KEY_A + 'a') { _Move(e - entry);break; }
                }
            }
            break;
    }
}

//
//      Keys, and a gamepad's buttons as keys. They are done outside of the keyboard's handler, as some take a while.
//
static volatile uint8_t pressed = 0;
static void _Handler(uint8_t code,uint8_t modifiers,bool isDown) { if (isDown && code < KEY_LEFTCTRL) pressed = code; }

#define REPEAT_FIRST    (400)
#define REPEAT_NEXT     (70)

static void _Poll(void) {
    static uint16_t padWas = 0;
    static uint8_t held = 0;
    static uint32_t repeatAt = 0;
    static const struct { uint16_t button;uint8_t code; } pad[] = {
        { HIDPAD_UP,KEY_UP },{ HIDPAD_DOWN,KEY_DOWN },{ HIDPAD_A,KEY_ENTER },{ HIDPAD_MENU,KEY_ENTER },{ HIDPAD_B,KEY_ESC },{ HIDPAD_VIEW,KEY_C },{ HIDPAD_Y,KEY_C }
    };
    uint8_t code = pressed;
    pressed = 0;
    if (code != 0) { held = code;repeatAt = COMClock() + REPEAT_FIRST; }
    else if (held != 0 && !KBDIsUSBKeyDown(held)) held = 0;
    else if ((held == KEY_UP || held == KEY_DOWN) && (int32_t)(COMClock() - repeatAt) >= 0) { code = held;repeatAt = COMClock() + REPEAT_NEXT; }
    const HIDGAMEPAD *g = HIDReadGamepad(0);
    const uint16_t now = (g != NULL && g->connected) ? g->buttons : 0;
    for (int i = 0;i < (int)(sizeof(pad) / sizeof(pad[0])) && code == 0;i++) if (now & ~padWas & pad[i].button) code = pad[i].code;
    padWas = now;
    if (code != 0) _Key(code);
}

void MENRun(void) {
    DSPInitialise();
    HIDInitialise();
    KBDSetKeyHandler(_Handler);
    for (int i = 1;i <= SLT_SLOTS;i++) SLTReadSlot(i,&slots[i]);
    _Draw();
    if (SLTProblem()[0] != '\0') _Message(SLTProblem(),BAD);
    while (COMAppRunning()) { COMUpdate();CTLUpdate();_Poll(); }
}
