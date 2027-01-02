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
//      Refresh does the launcher last. A slot is needed for the new one (see upgrade.c), so what is in it is kept on the card, and
//      upgrade.txt says which slot it was, until it has been put back.
//
//      It looks like the MEGA65's own menu of cores. look.h has the colours, the sizes and the words.
//

#include "loader.h"
#include "menu.h"
#include "usb_keycodes.h"
#include "look.h"
#include <strings.h>

#define SYSTEMS         "/systems/binaries"
#define SELECTED        SYSTEMS "/selected.txt"
#define GITHUB          "https://github.com/esp32-systems/%s/releases/latest/download/%s"
#define LATEST          "https://github.com/esp32-systems/%s/releases/latest"
#define MOST            (256)
#define TRIAL_MS        (3000)                                                      // A new launcher runs for this before it is kept
#define NEW_LAUNCHER    SYSTEMS "/" SLT_LAUNCHER "-board.bin"
#define UPGRADE         "/systems/upgrade.txt"                                      // <slot> <1 if it was in use> <new version>
#define KEPT            "/systems/upgrade.bin"                                      // What was in it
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

//
//      The display is COLUMNS by ROWS of square characters, in a border. The font's 5 dots across are made wider, and bolder.
//
static void _Character(int x,int y,char c,uint32_t ink,uint32_t paper) {
    const uint8_t *glyph = commonFont + ((c < 0x20 || c > 0x7E ? '?' : c) - 0x20) * 5;
    DSPFillRect(x,y,CELL,CELL,paper);
    for (int i = 0;i < 40;i++) {
        if (glyph[i / 8] & (1 << (i & 7))) DSPFillRect(x + (i / 8) * DOT_ACROSS,y + (i & 7) * DOT_DOWN,DOT_ACROSS + BOLD,DOT_DOWN,ink);
    }
}

static void _Print(int column,int row,const char *s,uint32_t ink,uint32_t paper) {
    for (;*s != '\0' && column < COLUMNS;s++,column++) _Character(LEFT + column * CELL,TOP + row * CELL,*s,ink,paper);
}

static void _Clear(int row,int rows,uint32_t paper) { DSPFillRect(LEFT,TOP + row * CELL,COLUMNS * CELL,rows * CELL,paper); }
static void _Show(int row,int rows) { DSPFlush(TOP + row * CELL,rows * CELL); }

static void _Bar(int row,const char *s,uint32_t colour) {                           // A whole line, in reverse
    _Clear(row,1,colour);_Print(0,row,s,SCREEN,colour);_Show(row,1);
}

static void _Title(const char *s) {                                                 // In the middle of the top line
    char line[COLUMNS * 2];
    const int length = strlen(s) > COLUMNS ? COLUMNS : strlen(s);
    snprintf(line,sizeof(line),"%*s%s",(COLUMNS - length) / 2,"",s);
    _Bar(0,line,FOOTER);
}

static bool isMessage = false;
static void _Message(const char *s) { char line[COLUMNS * 2];snprintf(line,sizeof(line)," %s",s);_Bar(ROWS - 1,line,MESSAGE);isMessage = true; }
static void _Help(void) {
    if (isFiles) _Bar(ROWS - 2,FILES_HELP_1,FOOTER);
    _Bar(ROWS - 1,isFiles ? FILES_HELP_2 : SLOTS_HELP,FOOTER);
    isMessage = false;
}

//
//      A build that isn't a release has more after its version : v1.0-2-g48c3. One before any release has only the commit.
//
static const char *_Version(const SLTPROGRAM *p) {
    static char version[33];
    const char *v = p->version;
    const int length = (v[0] == 'v' && v[1] >= '0' && v[1] <= '9') ? (int)strcspn(v,"-") : 0;
    snprintf(version,sizeof(version),"%.*s",length,v);
    return version;
}

//
//      A slot has three lines : (1), or >1< for the one that starts, and its name, then its version. Slot 0 is this.
//
static void _DrawSlot(int n) {
    const SLTPROGRAM *p = &slots[n];
    const bool isUsed = n == 0 || p->isUsed,isChosen = n == slot;
    const uint32_t colour = isUsed ? TEXT : EMPTY,ink = isChosen ? SCREEN : isUsed ? TEXT : EMPTY_TEXT,paper = isChosen ? colour : SCREEN;
    char line[COLUMNS * 2];
    _Clear(n * SLOT_ROWS,SLOT_ROWS,paper);
    snprintf(line,sizeof(line),n == selected && n != 0 ? ">%d<  %.32s" : "(%d)  %.32s",n,n == 0 ? LAUNCHER : p->isUsed ? SLTTitle(p) : "Empty Slot");
    _Print(1,n * SLOT_ROWS + 1,line,ink,paper);
    if (isUsed) _Print(6,n * SLOT_ROWS + 2,_Version(p),isChosen ? SCREEN : VERSION,paper);
    _Show(n * SLOT_ROWS,SLOT_ROWS);
}

static void _DrawFile(int n) {
    const int top = (entry >= LIST_ROWS) ? entry - LIST_ROWS + 1 : 0,i = top + n,row = LIST_ROW + n;
    const bool isChosen = i < count && i == entry;
    char line[COLUMNS * 2] = "";
    const char *version = "";
    uint32_t colour = TEXT;
    if (i < count) {
        const SLTPROGRAM *p = &entries[i].program;
        if (entries[i].online != NULL) { colour = ONLINE;snprintf(line,sizeof(line),"%.30s",entries[i].online->title);version = "GitHub"; }
        else if (p->isUsed && p->size <= SLT_SIZE) { snprintf(line,sizeof(line),"%.30s",SLTTitle(p));version = _Version(p); }
        else { colour = WRONG;snprintf(line,sizeof(line),"%.24s",entries[i].file);version = p->isUsed ? "too big" : "not a system"; }
    }
    _Clear(row,1,isChosen ? colour : SCREEN);
    _Print(1,row,line,isChosen ? SCREEN : colour,isChosen ? colour : SCREEN);
    _Print(COLUMNS - 1 - strlen(version),row,version,isChosen ? SCREEN : colour,isChosen ? colour : SCREEN);
    _Show(row,1);
}

static void _DrawRows(void) { for (int i = 0;i < (isFiles ? LIST_ROWS : SLT_SLOTS + 1);i++) { if (isFiles) _DrawFile(i); else _DrawSlot(i); } }

static void _Draw(void) {
    char line[COLUMNS * 2];
    DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,BORDER);
    _Clear(0,ROWS,SCREEN);
    snprintf(line,sizeof(line),FILES_TITLE,slot);
    if (isFiles) _Title(line);
    _DrawRows();
    _Help();
    DSPFlush(0,DSP_HEIGHT);
}

// *******************************************************************************************
//
//                                      Doing things
//
// *******************************************************************************************

static const char *_Name(const ENTRY *e) { return e->online != NULL ? e->online->title : e->program.isUsed ? SLTTitle(&e->program) : ""; }

static int _Rank(const ENTRY *e) { return e->online != NULL ? 1 : e->program.isUsed ? 0 : 2; }

static int _Compare(const void *a,const void *b) {                                  // On the card, then on GitHub, then what isn't a system
    const ENTRY *x = a,*y = b;
    if (_Rank(x) != _Rank(y)) return _Rank(x) - _Rank(y);
    const int c = strcasecmp(_Name(x),_Name(y));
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
        else if (strcmp(entries[i].program.project,SLT_LAUNCHER) == 0) entries[i--] = entries[--count];     // Not for a slot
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

static uint32_t barColour = MESSAGE;
static void _Progress(int percent) {                                                // The bottom line fills from the left
    const int x = LEFT + CELL,width = (COLUMNS - 2) * CELL;
    _Clear(ROWS - 1,1,SCREEN);
    DSPFillRect(x,TOP + (ROWS - 1) * CELL + 2,width,CELL - 4,PROGRESS);
    DSPFillRect(x,TOP + (ROWS - 1) * CELL + 2,width * percent / 100,CELL - 4,barColour);
    _Show(ROWS - 1,1);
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
    barColour = MESSAGE;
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
//      Somewhere on the card for each system's games, and for its ROMs, if they aren't there, whether or not it is in a slot : so
//      they can be filled before it is. (No card : nothing is made.)
//
void MENMakeDirectories(void) {
    static char *const places[] = { "/software","/systems/roms" };
    char name[FS_MAXFILENAMESIZE * 2];
    if (!STGIsAvailable()) return;
    FSCreateDirectory("/systems");FSCreateDirectory(SYSTEMS);FSCreateDirectory("/systems/roms");FSCreateDirectory("/software");
    for (int i = 0;i < SLT_SYSTEMS;i++) {
        for (int j = 0;j < 2;j++) { snprintf(name,sizeof(name),"%s/%s",places[j],sltSystems[i].repository);FSCreateDirectory(name); }
    }
}

//
//      Put a file in every slot that has an older one. The result is why it stopped, or NULL.
//
static const char *_UpdateSlots(const SLTSYSTEM *s,const char *file,const char *version,bool *isUpdated) {
    char line[COLUMNS * 2],name[FS_MAXFILENAMESIZE * 2];
    snprintf(name,sizeof(name),SYSTEMS "/%s",file);
    for (int i = 1;i <= SLT_SLOTS;i++) {
        if (i == SLTRunningSlot() || !_IsSystem(&slots[i],s) || !_IsOlder(&slots[i],version)) continue;
        snprintf(line,sizeof(line),"Updating %.24s to %.12s",s->title,version);
        _Title(line);
        _Progress(0);
        const bool isDone = SLTCopy(i,name,_Progress);
        SLTReadSlot(i,&slots[i]);
        if (!isDone) return SLTProblem();
        *isUpdated = true;
    }
    return NULL;
}

//
//      One has been fetched : show its version in the list straight away.
//
static void _ShowFetched(const char *file) {
    char name[FS_MAXFILENAMESIZE * 2];
    snprintf(name,sizeof(name),SYSTEMS "/%s",file);
    for (int i = 0;i < count;i++) {
        ENTRY *e = &entries[i];
        if (strcasecmp(e->file,file) != 0) continue;
        if (SLTReadFile(name,&e->program)) { e->online = NULL;entry = i; }
    }
    _DrawRows();
}

//
//      Bring one up to date from GitHub, on the card and in the slots. It is only fetched if what is on the card is older.
//
static const char *_RefreshOne(const SLTSYSTEM *s,bool *isUpdated) {
    char line[COLUMNS * 2],version[32],url[256],file[FS_MAXFILENAMESIZE+1];
    const ENTRY *e = _OnCard(s);
    bool isInSlot = false,isOld = false;
    for (int i = 1;i <= SLT_SLOTS;i++) if (_IsSystem(&slots[i],s)) isInSlot = true;
    if (e == NULL && !isInSlot) return NULL;
    snprintf(line,sizeof(line),"Checking %.32s",s->title);
    _Title(line);
    snprintf(url,sizeof(url),LATEST,s->repository);
    if (!NETLatest(url,version,sizeof(version))) return NETProblem();

    if (e != NULL) isOld = _IsOlder(&e->program,version);
    else for (int i = 1;i <= SLT_SLOTS;i++) if (_IsSystem(&slots[i],s) && _IsOlder(&slots[i],version)) isOld = true;
    if (!isOld) return NULL;                                                        // (The slots have had what is on the card.)
    snprintf(line,sizeof(line),"Updating %.24s to %.12s",s->title,version);
    _Title(line);
    if (!_Fetch(s)) return NETProblem();
    *isUpdated = true;
    snprintf(file,sizeof(file),"%s-board.bin",s->project);
    _ShowFetched(file);
    return _UpdateSlots(s,file,version,isUpdated);
}

// *******************************************************************************************
//
//                                  A new launcher
//
// *******************************************************************************************

static const SLTSYSTEM launcher = { SLT_LAUNCHER,LAUNCHER,"loader" };

static bool _IsNewOnCard(SLTPROGRAM *p) { return SLTReadFile(NEW_LAUNCHER,p) && strcmp(p->project,SLT_LAUNCHER) == 0 && _IsOlder(&slots[0],p->version); }

static bool _WriteUpgrade(int n,const char *version) {
    char text[64];
    snprintf(text,sizeof(text),"%d %d %s\n",n,slots[n].isUsed,version);
    const int32_t h = FSOpenMode(UPGRADE,FSMODE_WRITE | FSMODE_CREATE);
    if (h < 0) return false;
    const bool ok = FSWrite(h,text,strlen(text)) == (int32_t)strlen(text);
    return FSClose(h) >= 0 && ok;
}

//
//      false : there is none, or it can't be read.
//
static bool _ReadUpgrade(int *n,int *wasUsed,char *version) {
    char text[64] = "";
    const int32_t h = STGIsAvailable() ? FSOpenMode(UPGRADE,FSMODE_READ) : -1;
    if (h < 0) return false;
    FSRead(h,text,sizeof(text) - 1);FSClose(h);
    return sscanf(text,"%d %d %32s",n,wasUsed,version) == 3 && *n >= 1 && *n <= SLT_SLOTS;
}

bool MENIsUpgrading(void) { int n,wasUsed;char version[33];return _ReadUpgrade(&n,&wasUsed,version); }

//
//      Put the new one in an empty slot, or the last, and start it. It only returns if it can't, with why.
//
static const char *_StartUpgrade(const SLTPROGRAM *p) {
    char line[COLUMNS * 2];
    int n = 1;
    while (n < SLT_SLOTS && slots[n].isUsed) n++;
    if (SLTIsInSlot()) return "Restart to finish the last upgrade";
    if (!SLTCanUpgrade(NEW_LAUNCHER)) return SLTProblem();
    if (slots[n].isUsed) {
        snprintf(line,sizeof(line),"Keeping slot %d on the SD card",n);
        _Title(line);_Progress(0);
        if (!SLTSave(n,KEPT,_Progress)) { FSDelete(KEPT);return SLTProblem(); }
    }
    if (!_WriteUpgrade(n,p->version)) { FSDelete(UPGRADE);return "The SD card can't be written"; }
    snprintf(line,sizeof(line),"New launcher, %.12s",p->version);
    _Title(line);_Progress(0);
    if (SLTCopy(n,NEW_LAUNCHER,_Progress)) SLTStart(n);
    return SLTProblem();
}

//
//      The card's, which needs no network, or GitHub's. NULL : it is up to date.
//
static const char *_RefreshLauncher(bool isOnline) {
    SLTPROGRAM p;
    char version[32],url[256];
    if (!_IsNewOnCard(&p)) {
        if (!isOnline) return NULL;
        _Title("Checking the launcher");
        snprintf(url,sizeof(url),LATEST,launcher.repository);
        if (!NETLatest(url,version,sizeof(version))) return NETProblem();
        if (!_IsOlder(&slots[0],version)) return NULL;
        _Title("Fetching the new launcher");
        if (!_Fetch(&launcher)) return NETProblem();
        if (!_IsNewOnCard(&p)) return "GitHub's launcher isn't right";
    }
    return _StartUpgrade(&p);
}

//
//      Afterwards, or if it didn't work : the slot as it was. The result is what to say, or NULL.
//
static const char *_EndUpgrade(void) {
    static char said[COLUMNS * 2];
    char version[33];
    int n,wasUsed;
    const char *result = NULL;
    if (_ReadUpgrade(&n,&wasUsed,version)) {
        if (wasUsed) {
            snprintf(said,sizeof(said),"Putting slot %d back",n);
            _Title(said);_Progress(0);
            if (!SLTCopy(n,KEPT,_Progress)) return SLTProblem();                    // (It tries again next time.)
        }
        else SLTEmpty(n);
        FSDelete(UPGRADE);FSDelete(KEPT);
        SLTReadSlot(n,&slots[n]);
        if (strcmp(version,SLTOwnVersion()) == 0) snprintf(said,sizeof(said),"The launcher is now %.12s",version);
        else snprintf(said,sizeof(said),"Launcher %.12s didn't start",version);
        result = said;
    }
    for (int i = 1;i <= SLT_SLOTS;i++) {                                            // One that was put in a slot by hand
        if (slots[i].isUsed && strcmp(slots[i].project,SLT_LAUNCHER) == 0) { SLTEmpty(i);SLTReadSlot(i,&slots[i]); }
    }
    return result;
}

static void _Blank(void) { DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,BORDER);_Clear(0,ROWS,SCREEN);DSPFlush(0,DSP_HEIGHT); }

void MENInstall(void) {
    char line[COLUMNS * 2];
    DSPInitialise();
    _Blank();
    snprintf(line,sizeof(line),"Installing launcher %.12s",SLTOwnVersion());
    _Title(line);
    _Progress(0);
    SLTInstall(_Progress);
}

//
//      The slots from the card first, which needs no network. Then GitHub. The launcher is last, as it starts again.
//
static void _Refresh(void) {
    char line[COLUMNS * 2];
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
    const char *whyLauncher = _RefreshLauncher(why == NULL);
    if (why == NULL) why = whyLauncher;
    _ShowFiles();                                                                   // With their versions now
    if (why != NULL && updated == 0) snprintf(line,sizeof(line),"%s",why);
    else if (why != NULL) snprintf(line,sizeof(line),"%d updated. %s",updated,why);
    else if (updated == 0) strcpy(line,"Everything is up to date");
    else snprintf(line,sizeof(line),"%d updated",updated);
    _Message(line);
}

static void _PutInSlot(void) {
    if (count == 0) return;
    if (slot == SLTRunningSlot()) { _Message("The new launcher is in this slot");return; }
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
    if (isDone) isFiles = false;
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
        _DrawRows();
    } else {
        const int was = slot;
        slot = (slot - 1 + ((by > 0) ? 1 : SLT_SLOTS - 1)) % SLT_SLOTS + 1;
        _DrawSlot(was);_DrawSlot(slot);
    }
}

//
//      The next one that starts with a letter, going round.
//
static void _Letter(char c) {
    if (isFiles) {
        for (int i = 1;i <= count;i++) {
            const int e = (entry + i) % count;
            if ((_Name(&entries[e])[0] | 0x20) == c) { entry = e;_DrawRows();return; }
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
            else if (!isFiles && code >= KEY_1 && code < KEY_1 + SLT_SLOTS) {         // A number runs one, and with Ctrl changes it
                const int was = slot;
                slot = code - KEY_1 + 1;
                _DrawSlot(was);_DrawSlot(slot);
                if (KBDIsUSBKeyDown(KEY_LEFTCTRL) || KBDIsUSBKeyDown(KEY_RIGHTCTRL)) _ShowFiles(); else _RunSlot();
            }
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
    _Blank();
    const char *said = SLTIsInSlot() ? NULL : _EndUpgrade();
    if (selected != 0 && !slots[selected].isUsed) { selected = 0;slot = 1; }        // The card's file remembers one that has gone
    snprintf(slots[0].version,sizeof(slots[0].version),"%s",SLTOwnVersion());      // Shown under its name
    _Draw();
    if (said != NULL) _Message(said);
    else if (SLTProblem()[0] != '\0') _Message(SLTProblem());
    if (SLTIsInSlot() && !SLTIsProven()) {                                          // All of it has started, and it runs
        _Message("Trying the new launcher");
        for (const uint32_t from = COMClock();COMClock() - from < TRIAL_MS;) { COMUpdate();CTLUpdate(); }
        SLTProve();
        _Message(SLTProblem());
    }
    while (COMAppRunning()) { COMUpdate();CTLUpdate();_Poll(); }
}
