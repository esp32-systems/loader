// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   Start the selected slot, or show the menu if Shift is held
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "loader.h"
#include "menu.h"
#include "usb_keycodes.h"

#define WAIT_MS         (5000)                                                      // The most to wait for a keyboard
#define LONGER_MS       (1500)                                                      // and then for Shift

static bool _IsShiftDown(void) { return KBDIsUSBKeyDown(KEY_LEFTSHIFT) || KBDIsUSBKeyDown(KEY_RIGHTSHIFT); }

//
//      A keyboard is asked what is held down as soon as it is found, about a second from the start. Some may not say, so Shift
//      can be pressed for a little longer. (There is no Ctrl Alt AltGr here : it would start again for as long as it was held.)
//
static bool _IsMenuWanted(void) {
    while (COMClock() < WAIT_MS && !_IsShiftDown() && USBKeyboardsAsked() == 0) COMUpdate();
    for (const uint32_t from = COMClock();COMClock() - from < LONGER_MS && !_IsShiftDown();) COMUpdate();
    USBStopAsking();
    LOG("Shift %d, keyboards %d, at %dms",_IsShiftDown(),USBKeyboardsAsked(),(int)COMClock());
    return _IsShiftDown();
}

int MAINPROGRAM(void) {
    if (SLTIsInSlot() && SLTIsProven()) { SLTStopUSB();MENInstall(); }              // A new launcher. (It only returns if it can't.)
    STGInitialise();
    KBDInitialise();
    const int slot = MENReadSelected();
    const uint32_t start = COMClock();
    MENMakeDirectories();
    LOG("The card's directories took %dms",(int)(COMClock() - start));
    SLTPROGRAM p;
    if (slot != 0) SLTReadSlot(slot,&p);
    if (!SLTIsMenuWanted() && !SLTIsInSlot() && !MENIsUpgrading() && slot != 0 && p.isUsed && !_IsMenuWanted()) SLTStart(slot);
    USBStopAsking();                                                                // The menu has the keys as they are pressed
    MENRun();
    return 0;
}
