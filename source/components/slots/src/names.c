// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      names.c
//      Purpose :   What to call each system : a program has only its short name inside it
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <string.h>
#include "slots_module.h"

static const struct { const char *project,*title; } names[] = {
    { "a3000","Acorn Archimedes" },
    { "ace","Jupiter Ace" },
    { "agon","Agon Light" },
    { "alto","Xerox Alto" },
    { "amiga","Commodore Amiga" },
    { "apple2","Apple II" },
    { "aquarius","Aquarius+" },
    { "atari-5200","Atari 5200" },
    { "atari7800","Atari 7800 and 2600" },
    { "atari8","Atari 8-bit" },
    { "atariste","Atari STE" },
    { "atom","Acorn Atom" },
    { "bbc","BBC Micro and Master" },
    { "beta","Dragon Beta" },
    { "c128","Commodore 128" },
    { "c65","Commodore 65" },
    { "cadr","MIT CADR" },
    { "cassvision","Epoch Cassette Vision" },
    { "coco","Tandy CoCo and Dragon" },
    { "colecovision","ColecoVision" },
    { "comx35","COMX-35" },
    { "cpc","Amstrad CPC" },
    { "crvision","CreatiVision" },
    { "cybervision","Cybervision" },
    { "dai","DAI" },
    { "enterprise","Elan Enterprise" },
    { "flare","Flare One" },
    { "gametank","GameTank" },
    { "genesis","Sega Genesis" },
    { "iigs","Apple IIgs" },
    { "intv","Mattel Intellivision" },
    { "lispm","Lisp machine" },
    { "lynx","Camputers Lynx" },
    { "mindset","Mindset" },
    { "msx","MSX turbo R" },
    { "mz700","Sharp MZ-700" },
    { "nabu","NABU" },
    { "neo","Neo6502" },
    { "nes","Nintendo NES" },
    { "next","Spectrum Next" },
    { "oberon","Oberon" },
    { "oric","Oric" },
    { "pico_8","PICO-8" },
    { "plus4","Commodore Plus/4" },
    { "pv1000","Casio PV-1000" },
    { "ql","Sinclair QL" },
    { "sam","SAM Coupe" },
    { "smalltalk-80","Smalltalk-80" },
    { "snes","Super Nintendo" },
    { "studio4","RCA Studio IV" },
    { "ti99_2","TI-99/2" },
    { "ti99_4a","TI-99/4A" },
    { "ti99_8","TI-99/8" },
    { "trs80","TRS-80 Model I, III and 4" },
    { "vic20","Commodore VIC-20" },
    { "x16","Commander X16" },
    { "x1","Sharp X1" },
    { "x65","X65" }
};

const char *SLTTitle(const SLTPROGRAM *p) {
    for (int i = 0;i < (int)(sizeof(names) / sizeof(names[0]));i++) if (strcmp(p->project,names[i].project) == 0) return names[i].title;
    return p->project;                                                              // A new one
}
