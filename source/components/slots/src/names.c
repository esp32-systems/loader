// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      names.c
//      Purpose :   What to call each system : and where it is on GitHub
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <string.h>
#include "slots_module.h"

//
//      A program has only its short name inside it. Its file there is that, with -board.bin after it.
//
const SLTSYSTEM sltSystems[SLT_SYSTEMS] = {
    { "a3000","Acorn Archimedes","acorn-archimedes" },
    { "ace","Jupiter Ace","jupiter-ace" },
    { "agon","Agon Light","agon-light" },
    { "alto","Xerox Alto","xerox-alto" },
    { "amiga","Commodore Amiga","amiga-1200" },
    { "apple2","Apple II","apple-ii" },
    { "apple-macintosh-lc","Apple Macintosh LC","apple-macintosh-lc" },
    { "aquarius","Aquarius+","aquarius-plus" },
    { "arcadia","Emerson Arcadia 2001","emerson-arcadia" },
    { "astrocade","Bally Astrocade","bally-astrocade" },
    { "atari-5200","Atari 5200","atari-5200" },
    { "atari7800","Atari 7800 and 2600","atari-7800" },
    { "atari8","Atari 8-bit","atari-8-bit" },
    { "atariste","Atari STE","atari-mega-ste" },
    { "atom","Acorn Atom","acorn-atom" },
    { "bbc","BBC Micro and Master","acorn-bbc-micro" },
    { "beta","Dragon Beta","dragon-beta" },
    { "c128","Commodore 128","commodore-128" },
    { "c64","Commodore 64","commodore-64" },
    { "c65","Commodore 65","commodore-65" },
    { "c900","Commodore 900","commodore-900" },
    { "cadr","MIT CADR","cadr" },
    { "cassvision","Epoch Cassette Vision","epoch-cassettevision" },
    { "channelf","Fairchild Channel F","fairchild-channel-f" },
    { "coco","Tandy CoCo and Dragon","tandy-coco-dragon" },
    { "colecovision","ColecoVision","colecovision" },
    { "comx35","COMX-35","comx-35" },
    { "cpc","Amstrad CPC","amstrad-cpc" },
    { "crvision","CreatiVision","creativision" },
    { "cybervision","Cybervision","cybervision" },
    { "dai","DAI","dai" },
    { "enterprise","Elan Enterprise","elan-enterprise" },
    { "f256","Foenix F256","foenix-f256" },
    { "flare","Flare One","flare-one" },
    { "gametank","GameTank","gametank" },
    { "genesis","Sega Genesis","genesis" },
    { "iigs","Apple IIgs","apple-iigs" },
    { "interact","Interact","interact" },
    { "intv","Mattel Intellivision","mattel-intellivision" },
    { "lynx","Camputers Lynx","camputers-lynx" },
    { "mc10","Tandy MC-10","tandy-mc10" },
    { "microbee","MicroBee","microbee" },
    { "mindset","Mindset","mindset" },
    { "msx","MSX turbo R","msx-turbor" },
    { "mz700","Sharp MZ-700","sharp-mz700" },
    { "nabu","NABU","nabu" },
    { "neo","Neo6502","neo6502" },
    { "nes","Nintendo NES","nes" },
    { "next","Spectrum Next","spectrum-next" },
    { "oberon","Oberon","oberon" },
    { "odyssey2","Magnavox Odyssey 2","magnavox-odyssey2" },
    { "oric","Oric","oric" },
    { "pico_8","PICO-8","pico-8" },
    { "pet","Commodore PET","commodore-pet" },
    { "plus4","Commodore Plus/4","commodore-plus4" },
    { "cortex","Powertran Cortex","powertran-cortex" },
    { "pv1000","Casio PV-1000","casio-pv1000" },
    { "ql","Sinclair QL","sinclair-ql" },
    { "sam","SAM Coupe","sam-coupe" },
    { "smalltalk-80","Smalltalk-80","smalltalk-80" },
    { "snes","Super Nintendo","snes" },
    { "spectrum","Sinclair ZX Spectrum","sinclair-spectrum" },
    { "studio2","RCA Studio II and III","rca-studio-ii" },
    { "studio4","RCA Studio IV","rca-studio-iv" },
    { "ti99_2","TI-99/2","ti99-2" },
    { "ti99_4a","TI-99/4A","ti99-4a" },
    { "ti99_8","TI-99/8","ti99-8" },
    { "trs80","TRS-80 Model I, III and 4","trs-80" },
    { "vectrex","Vectrex","vectrex" },
    { "videobrain","VideoBrain","videobrain" },
    { "vic20","Commodore VIC-20","commodore-vic20" },
    { "x16","Commander X16","commander-x16" },
    { "x1","Sharp X1","sharp-x1" },
    { "x65","X65","x65" },
    { "zx81","Sinclair ZX81","sinclair-zx81" }
};

const char *SLTTitle(const SLTPROGRAM *p) {
    for (int i = 0;i < SLT_SYSTEMS;i++) if (strcmp(p->project,sltSystems[i].project) == 0) return sltSystems[i].title;
    return p->project;                                                              // A new one
}
