// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      look.h
//      Purpose :   How the menus look : change these, then "make run" in source/loader
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

//
//      Colours, as red, green and blue. They are the Commodore 65's.
//
#define BORDER          (0x000000)
#define SCREEN          (0x0000CC)                                                  // The background, and the letters in a bar
#define TEXT            (0xFFFFFF)                                                  // Names, and the bar that is chosen
#define VERSION         (0xCCCCCC)
#define EMPTY           (0xFFEE00)                                                  // The bar on a slot with nothing in it
#define EMPTY_TEXT      (0x8888FF)                                                  // and its words, when it isn't chosen
#define FOOTER          (0xFFFFFF)                                                  // The title, and the keys at the bottom
#define MESSAGE         (0xFFEE00)                                                  // What is said there, and how far it has got
#define PROGRESS        (0x000066)                                                  // The part of it still to do
#define ONLINE          (0x99CCFF)                                                  // Not on the card, but on GitHub
#define WRONG           (0xFF7777)                                                  // A file that isn't a system
//
//      Sizes. 40 by 25 characters, each CELL display dots square : 24 makes it 960 by 600.
//
#define COLUMNS         (40)
#define ROWS            (25)
#define CELL            (24)
#define DOT_ACROSS      (4)                                                         // Of the 5 by 8 font
#define DOT_DOWN        (CELL / 8)
#define BOLD            (2)                                                         // How much wider each dot is. 0 is thin
#define LEFT            ((DSP_WIDTH - COLUMNS * CELL) / 2)
#define TOP             ((DSP_HEIGHT - ROWS * CELL) / 2)
#define SLOT_ROWS       (3)                                                         // Lines for each slot
#define LIST_ROW        (2)                                                         // The first system in the second menu
#define LIST_ROWS       (ROWS - 2 - LIST_ROW - 1)
//
//      Words. 40 characters is the most.
//
#define LAUNCHER        "ESP Systems Launcher"                                      // Slot 0
#define SLOTS_HELP      "  <1>-<7> Launch   <CTRL>+<1>-<7> Edit"
#define FILES_TITLE     "Select system for slot %d"
#define FILES_HELP_1    " <RETURN> Put in slot     <TAB> Refresh"
#define FILES_HELP_2    " <A>-<Z> Find               <ESC> Abort"
