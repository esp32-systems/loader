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

//      The first has the slots and what is in them. Return runs one, and it is the one that starts from then on. Tab goes to the
//      second, which has the programs in /systems/binaries, and in magenta those that are only on GitHub. Return there puts one in the
//      slot, over what was in it. If it is on GitHub it is fetched to there first. Tab there brings
//      the slots up to date from the card, and then both from GitHub.
//
//      The slot that starts is kept in selected.txt, there.
//

#include "loader.h"
#include "menu.h"
#include "usb_keycodes.h"
#include <strings.h>

#define SYSTEMS         "/systems/binaries"
#define SELECTED        SYSTEMS "/selected.txt"
#define GITHUB          "https://github.com/esp32-systems/%s/releases/latest/download/%s"
#define LATEST          "https://github.com/esp32-systems/%s/releases/latest"
#define MOST            (256)
#define SCALE           (3)                                                         // Across. Text is twice as high as it is wide
#define DOWN            (SCALE * 2)
#define COLUMNS         (49)                                                        // 70% of the display each way, so 15% is border
#define WIDTH           (DSP_WIDTH * 70 / 100)
#define HEIGHT          (DSP_HEIGHT * 70 / 100)
#define LEFT            ((DSP_WIDTH - WIDTH) / 2)
#define TOP             ((DSP_HEIGHT - HEIGHT) / 2)
#define TEXT_HEIGHT     (8 * DOWN)
#define SPACING         (4)                                                         // Lines between entries
#define TITLE_Y         (TOP + 6)
#define LIST_Y          (TITLE_Y + TEXT_HEIGHT + 16)
#define HELP_Y          (LIST_Y + LIST_ROWS * (TEXT_HEIGHT + SPACING) + 14)         // Messages are here too, until a key
#define LIST_ROWS       (7)

#define HEADING         (0x00FFFF)                                                  // The top line, and the keys at the bottom
#define TEXT            (0xFF0000)                                                  // The rest, on the bar or not
#define DEFAULT         (0x00A000)                                                  // but for the one that starts
#define ONLINE          (0xFF00FF)                                                  // Not on the card
#define BAR             (0xFFFF00)                                                  // The one chosen

typedef struct {
    char file[FS_MAXFILENAMESIZE+1];
    SLTPROGRAM program;
    const SLTSYSTEM *online;                                                        // It isn't on the card, but GitHub has it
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
    FSCreateDirectory("/systems");FSCreateDirectory(SYSTEMS);
    const int32_t h = FSOpenMode(SELECTED,FSMODE_WRITE | FSMODE_CREATE);
    if (h < 0) return;                                                              // (No card. It runs, but isn't kept.)
    FSWrite(h,text,strlen(text));FSClose(h);
}

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

static void _Text(int y,const char *s,uint32_t ink,bool isChosen) {                 // In the middle
    const uint32_t paper = isChosen ? BAR : 0;
    int length = strlen(s);
    if (length > COLUMNS) length = COLUMNS;
    const int left = (DSP_WIDTH - (length * 6 - 1) * SCALE) / 2;
    DSPFillRect(LEFT,y,WIDTH,TEXT_HEIGHT,paper);
    for (int column = 0;column < length;column++) {
        const char c = s[column];
        const uint8_t *glyph = commonFont + ((c < 0x20 || c > 0x7E ? '?' : c) - 0x20) * 5;
        for (int i = 0;i < 40;i++) {
            if (glyph[i / 8] & (1 << (i & 7))) DSPFillRect(left + (column * 6 + i / 8) * SCALE,y + SCALE + (i & 7) * DOWN,SCALE,DOWN,ink);
        }
    }
    DSPFlush(y,TEXT_HEIGHT);
}

static bool isMessage = false;
static void _Message(const char *s) { _Text(HELP_Y,s,TEXT,false);isMessage = true; }
static void _Help(void) {
    _Text(HELP_Y,isFiles ? "Return : put it in   Tab : refresh   Esc : back" : "Return : run it     Tab : change it",HEADING,false);
    isMessage = false;
}

//
//      A build that isn't a release has more after its version : v1.0-2-g48c3. One before any release has only the commit.
//
static void _Describe(const SLTPROGRAM *p,char *line) {
    const char *v = p->version;
    const int length = (v[0] == 'v' && v[1] >= '0' && v[1] <= '9') ? (int)strcspn(v,"-") : 0;
    snprintf(line,COLUMNS + 1,"%.32s%s%.*s",SLTTitle(p),length ? "   " : "",length,v);
}

static void _DrawRow(int n) {
    char line[COLUMNS+1] = "";
    if (!isFiles) {
        const SLTPROGRAM *p = &slots[n + 1];
        if (p->isUsed) _Describe(p,line); else strcpy(line,"(empty)");
        _Text(LIST_Y + n * (TEXT_HEIGHT + SPACING),line,(n + 1 == selected) ? DEFAULT : TEXT,n + 1 == slot);
        return;
    }
    const int top = (entry >= LIST_ROWS) ? entry - LIST_ROWS + 1 : 0,i = top + n;
    if (i < count) {
        const SLTPROGRAM *p = &entries[i].program;
        if (entries[i].online != NULL) snprintf(line,sizeof(line),"%s",entries[i].online->title);
        else if (p->isUsed && p->size <= SLT_SIZE) _Describe(p,line);
        else snprintf(line,sizeof(line),"%.28s : %s",entries[i].file,p->isUsed ? "too big" : "not a system");
    }
    _Text(LIST_Y + n * (TEXT_HEIGHT + SPACING),line,(i < count && entries[i].online != NULL) ? ONLINE : TEXT,i < count && i == entry);
}

static void _DrawRows(void) { for (int i = 0;i < (isFiles ? LIST_ROWS : SLT_SLOTS);i++) _DrawRow(i); }

static void _Draw(void) {
    char line[COLUMNS+1];
    DSPFillRect(LEFT,TOP,WIDTH,HEIGHT,0);
    if (!isFiles) strcpy(line,"Systems");
    else if (slots[slot].isUsed) snprintf(line,sizeof(line),"Replace %.32s with",SLTTitle(&slots[slot]));
    else strcpy(line,"Put in the empty slot");
    _Text(TITLE_Y,line,HEADING,false);
    _DrawRows();
    _Help();
    DSPFlush(0,DSP_HEIGHT);
}

// *******************************************************************************************
//
//                                      Doing things
//
// *******************************************************************************************

static const char *_Title(const ENTRY *e) { return e->online != NULL ? e->online->title : e->program.isUsed ? SLTTitle(&e->program) : ""; }

static int _Rank(const ENTRY *e) { return e->online != NULL ? 1 : e->program.isUsed ? 0 : 2; }

static int _Compare(const void *a,const void *b) {                                  // On the card, then on GitHub, then what isn't a system
    const ENTRY *x = a,*y = b;
    if (_Rank(x) != _Rank(y)) return _Rank(x) - _Rank(y);
    const int c = strcasecmp(_Title(x),_Title(y));
    return c ? c : strcasecmp(x->file,y->file);
}

static void _ShowFiles(void) {
    if (entries == NULL) entries = malloc(sizeof(ENTRY) * MOST);
    if (entries == NULL) return;
    _Message("Reading the SD card");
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
        entries[i].online = NULL;
        if (!SLTReadFile(name,&entries[i].program)) entries[i].program.isUsed = false;
    }
    const int onCard = count;
    for (int i = 0;i < SLT_SYSTEMS && count < MOST;i++) {
        bool isThere = false;
        for (int j = 0;j < onCard;j++) if (entries[j].program.isUsed && strcmp(entries[j].program.project,sltSystems[i].project) == 0) isThere = true;
        if (isThere) continue;
        ENTRY *e = &entries[count++];
        memset(e,0,sizeof(*e));
        e->online = &sltSystems[i];
        snprintf(e->file,sizeof(e->file),"%s-board.bin",sltSystems[i].project);
    }
    qsort(entries,count,sizeof(ENTRY),_Compare);
    isFiles = true;
    _Draw();
}

static uint32_t barColour = BAR;
static void _Progress(int percent) {                                                // A bar, filled from the left, over the help
    DSPFillRect(LEFT,HELP_Y,WIDTH,TEXT_HEIGHT,barColour);
    DSPFillRect(LEFT + SCALE,HELP_Y + SCALE,WIDTH - SCALE * 2,TEXT_HEIGHT - SCALE * 2,0);
    DSPFillRect(LEFT + SCALE,HELP_Y + SCALE,(WIDTH - SCALE * 2) * percent / 100,TEXT_HEIGHT - SCALE * 2,barColour);
    DSPFlush(HELP_Y,TEXT_HEIGHT);
}

//
//      The newest of a system, from GitHub to SYSTEMS. false : there is a message.
//
static bool _Fetch(const SLTSYSTEM *s) {
    char name[FS_MAXFILENAMESIZE * 2],url[256];
    snprintf(name,sizeof(name),SYSTEMS "/%s-board.bin",s->project);
    snprintf(url,sizeof(url),GITHUB,s->repository,name + sizeof(SYSTEMS));
    FSCreateDirectory("/systems");FSCreateDirectory(SYSTEMS);
    barColour = ONLINE;_Progress(0);
    const bool isHere = NETDownload(url,name,_Progress);
    barColour = BAR;
    if (!isHere) _Message(NETProblem());
    return isHere;
}

//
//      Is a program older than a version ? One built after a release (v1.1-2-g48c3) isn't older than it, and one with no version is.
//
static bool _IsOlder(const SLTPROGRAM *p,const char *version) {
    int major = 0,minor = 0,newMajor = 0,newMinor = 0;
    if (sscanf(version,"v%d.%d",&newMajor,&newMinor) != 2) return false;
    if (sscanf(p->version,"v%d.%d",&major,&minor) != 2) return true;
    return newMajor > major || (newMajor == major && newMinor > minor);
}

static bool _IsSystem(const SLTPROGRAM *p,const SLTSYSTEM *s) { return p->isUsed && strcmp(p->project,s->project) == 0; }

//
//      The newest of a system on the card, whatever its file is called, as it may have been copied there by hand. NULL : there is none.
//
static const ENTRY *_OnCard(const SLTSYSTEM *s) {
    const ENTRY *best = NULL;
    for (int i = 0;i < count;i++) {
        const ENTRY *e = &entries[i];
        if (e->online != NULL || !_IsSystem(&e->program,s) || e->program.size > SLT_SIZE) continue;
        if (best == NULL || _IsOlder(&best->program,e->program.version)) best = e;
    }
    return best;
}

//
//      Somewhere on the card for a system's games, and for its ROMs, if they aren't there. (No card : nothing is made.)
//
static void _MakeDirectories(const SLTPROGRAM *p) {
    static char *const places[] = { "","/systems/roms" };
    char name[FS_MAXFILENAMESIZE * 2];
    if (!p->isUsed || !STGIsAvailable()) return;
    FSCreateDirectory("/systems");FSCreateDirectory("/systems/roms");
    for (int i = 0;i < SLT_SYSTEMS;i++) {
        if (!_IsSystem(p,&sltSystems[i])) continue;
        for (int j = 0;j < 2;j++) { snprintf(name,sizeof(name),"%s/%s",places[j],sltSystems[i].repository);FSCreateDirectory(name); }
    }
}

//
//      Put a file in every slot that has an older one. The result is why it stopped, or NULL.
//
static const char *_UpdateSlots(const SLTSYSTEM *s,const char *file,const char *version,bool *isUpdated) {
    char line[COLUMNS+1],name[FS_MAXFILENAMESIZE * 2];
    snprintf(name,sizeof(name),SYSTEMS "/%s",file);
    for (int i = 1;i <= SLT_SLOTS;i++) {
        if (!_IsSystem(&slots[i],s) || !_IsOlder(&slots[i],version)) continue;
        snprintf(line,sizeof(line),"Updating %.24s to %.12s",s->title,version);
        _Text(TITLE_Y,line,HEADING,false);
        _Progress(0);
        const bool isDone = SLTCopy(i,name,_Progress);
        SLTReadSlot(i,&slots[i]);
        if (!isDone) return SLTProblem();
        _MakeDirectories(&slots[i]);
        *isUpdated = true;
    }
    return NULL;
}

//
//      Bring one up to date from GitHub, on the card and in the slots. It is only fetched if what is on the card is older.
//
static const char *_RefreshOne(const SLTSYSTEM *s,bool *isUpdated) {
    char line[COLUMNS+1],version[32],url[256],file[FS_MAXFILENAMESIZE+1];
    const ENTRY *e = _OnCard(s);
    bool isInSlot = false,isOld = false;
    for (int i = 1;i <= SLT_SLOTS;i++) if (_IsSystem(&slots[i],s)) isInSlot = true;
    if (e == NULL && !isInSlot) return NULL;
    snprintf(line,sizeof(line),"Checking %.32s",s->title);
    _Text(TITLE_Y,line,HEADING,false);
    snprintf(url,sizeof(url),LATEST,s->repository);
    if (!NETLatest(url,version,sizeof(version))) return NETProblem();

    if (e != NULL) isOld = _IsOlder(&e->program,version);
    else for (int i = 1;i <= SLT_SLOTS;i++) if (_IsSystem(&slots[i],s) && _IsOlder(&slots[i],version)) isOld = true;
    if (!isOld) return NULL;                                                        // (The slots have had what is on the card.)
    snprintf(line,sizeof(line),"Updating %.24s to %.12s",s->title,version);
    _Text(TITLE_Y,line,HEADING,false);
    if (!_Fetch(s)) return NETProblem();
    *isUpdated = true;
    snprintf(file,sizeof(file),"%s-board.bin",s->project);
    return _UpdateSlots(s,file,version,isUpdated);
}

//
//      The slots from the card first, which needs no network. Then GitHub.
//
static void _Refresh(void) {
    char line[COLUMNS+1];
    const char *why = NULL;
    bool isUpdated[SLT_SYSTEMS] = { false };
    int updated = 0;
    for (int i = 0;i < SLT_SYSTEMS && why == NULL;i++) {
        const ENTRY *e = _OnCard(&sltSystems[i]);
        if (e != NULL) why = _UpdateSlots(&sltSystems[i],e->file,e->program.version,&isUpdated[i]);
    }
    if (why == NULL) _Message("Asking GitHub");
    for (int i = 0;i < SLT_SYSTEMS && why == NULL;i++) why = _RefreshOne(&sltSystems[i],&isUpdated[i]);
    for (int i = 0;i < SLT_SYSTEMS;i++) updated += isUpdated[i];
    _ShowFiles();                                                                   // With their versions now
    if (why != NULL && updated == 0) snprintf(line,sizeof(line),"%s",why);
    else if (why != NULL) snprintf(line,sizeof(line),"%d updated. %s",updated,why);
    else if (updated == 0) strcpy(line,"Everything is up to date");
    else snprintf(line,sizeof(line),"%d updated",updated);
    _Message(line);
}

static void _PutInSlot(void) {
    if (count == 0) return;
    char name[FS_MAXFILENAMESIZE * 2];
    snprintf(name,sizeof(name),SYSTEMS "/%s",entries[entry].file);
    ENTRY *e = &entries[entry];
    if (e->online != NULL) {
        if (!_Fetch(e->online)) return;
        if (!SLTReadFile(name,&e->program)) { _Message(SLTProblem());return; }
        e->online = NULL;                                                           // It is on the card now
        _DrawRows();
    }
    _Progress(0);
    const bool isDone = SLTCopy(slot,name,_Progress);
    SLTReadSlot(slot,&slots[slot]);
    if (isDone) { _MakeDirectories(&slots[slot]);isFiles = false; }
    _Draw();
    if (!isDone) _Message(SLTProblem());
}

static void _RunSlot(void) {
    if (!slots[slot].isUsed) { _ShowFiles();return; }
    selected = slot;
    _WriteSelected();
    SLTStart(slot);
    _Draw();
    _Message(SLTProblem());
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

//
//      The next one that starts with a letter, going round.
//
static void _Letter(char c) {
    if (isFiles) {
        for (int i = 1;i <= count;i++) {
            const int e = (entry + i) % count;
            if ((_Title(&entries[e])[0] | 0x20) == c) { entry = e;_DrawRows();return; }
        }
    } else {
        for (int i = 0;i < SLT_SLOTS;i++) {
            const int s = (slot + i) % SLT_SLOTS + 1;
            if (slots[s].isUsed && (SLTTitle(&slots[s])[0] | 0x20) == c) { slot = s;_DrawRows();return; }
        }
    }
}

static void _Key(uint8_t code) {
    if (isMessage) _Help();
    switch (code) {
        case KEY_UP : _Move(-1);break;
        case KEY_DOWN : _Move(1);break;
        case KEY_PAGEUP : _Move(isFiles ? -LIST_ROWS : -1);break;
        case KEY_PAGEDOWN : _Move(isFiles ? LIST_ROWS : 1);break;
        case KEY_ENTER : case KEY_KPENTER : if (isFiles) _PutInSlot(); else _RunSlot();break;
        case KEY_TAB : if (isFiles) _Refresh(); else _ShowFiles();break;
        default :
            if (code == KEY_ESC && isFiles) { isFiles = false;_Draw(); }
            else if (code >= KEY_A && code <= KEY_Z) _Letter(code - KEY_A + 'a');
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
        { HIDPAD_UP,KEY_UP },{ HIDPAD_DOWN,KEY_DOWN },{ HIDPAD_A,KEY_ENTER },{ HIDPAD_MENU,KEY_ENTER },{ HIDPAD_B,KEY_ESC },{ HIDPAD_VIEW,KEY_TAB },{ HIDPAD_Y,KEY_TAB }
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
    if (SLTProblem()[0] != '\0') _Message(SLTProblem());
    while (COMAppRunning()) { COMUpdate();CTLUpdate();_Poll(); }
}
