#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      pretend.py
#       Purpose :   Makes an SD card and slots for the PC version, like the board's
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       pretend.py <directory>          only if it has no slots yet
#
#       The files have a program's heading, and no program.
#
# *******************************************************************************************

import os,re,struct,sys

HERE = os.path.dirname(os.path.abspath(__file__))
SLOTS = { 1:("a3000","v1.6"),2:("iigs","v1.2"),3:("atom","v1.4"),4:("atari7800","v1.2"),5:("comx35","v1.3"),6:("c128","v1.4") }

def write(name,project,version):
    with open(name,"wb") as f: f.write(b"\xE9" + bytes(31) + struct.pack("<I",0xABCD5432) + bytes(12) + version.encode().ljust(32,b"\0") + project.encode().ljust(32,b"\0"))

root = sys.argv[1]
if not os.path.isdir(os.path.join(root,"slots")):
    names = re.findall(r'\{ *"([^"]+)","',open(os.path.join(HERE,"..","components","slots","src","names.c")).read())
    for d in ("slots","systems/binaries"): os.makedirs(os.path.join(root,d),exist_ok = True)
    for slot,(project,version) in SLOTS.items(): write(os.path.join(root,"slots","%d.bin" % slot),project,version)
    for i,project in enumerate(names):                                          # Two of three are on the card
        if i % 3 != 2: write(os.path.join(root,"systems/binaries",project + "-board.bin"),project,"v1.%d" % (i % 5))
    with open(os.path.join(root,"systems/binaries/selected.txt"),"w") as f: f.write("1\n")
