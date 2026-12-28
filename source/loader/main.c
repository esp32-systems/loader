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

#define WAIT_MS         (3000)                                                      // The most to wait for a keyboard

static bool _IsShiftDown(void) { return KBDIsUSBKeyDown(KEY_LEFTSHIFT) || KBDIsUSBKeyDown(KEY_RIGHTSHIFT); }

//
//      A keyboard is asked what is held down as soon as it is found, about a second from the start.
//
static bool _IsMenuWanted(void) {
    while (COMClock() < WAIT_MS && !_IsShiftDown() && USBKeyboardsAsked() == 0) COMUpdate();
    COMUpdate();
    LOG("Shift %d, keyboards %d, at %dms",_IsShiftDown(),USBKeyboardsAsked(),(int)COMClock());
    return _IsShiftDown();
}

int MAINPROGRAM(void) {
    STGInitialise();
    KBDInitialise();
    const int slot = MENReadSelected();
    SLTPROGRAM p;
    if (slot != 0) SLTReadSlot(slot,&p);
    if (!SLTIsMenuWanted() && slot != 0 && p.isUsed && !_IsMenuWanted()) SLTStart(slot);
    MENRun();
    return 0;
}
