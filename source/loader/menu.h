// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu.h
//      Purpose :   The two menus
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

void MENMakeDirectories(void);                                                      // Every system's, on the card
void MENRun(void);                                                                  // Never returns
int MENReadSelected(void);                                                          // The slot to start, or 0
void MENInstall(void);                                                              // A new launcher, in a slot : put it in its place
bool MENIsUpgrading(void);                                                          // A slot has to be put back as it was
