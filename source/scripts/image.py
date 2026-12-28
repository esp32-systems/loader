# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      image.py
#       Purpose :   Put the bootloader, the slots' table and the launcher together, as one file.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 image.py <where they were built> <file>
#
#       It is for the start of the flash (0). The systems in the slots stay as they are.
#
import sys

PARTS = { 0x2000:"bootloader.bin",0x8000:"partitions.bin",0xD000:"ota_data_initial.bin",0x10000:"firmware.bin" }
SLOT = 0x200000

image = bytearray()
for start,name in PARTS.items():
    if len(image) > start: sys.exit(name + " overlaps what is before it")
    image += b"\xFF" * (start - len(image))
    with open(sys.argv[1] + "/" + name,"rb") as f: image += f.read()
if len(image) > SLOT: sys.exit("The launcher is too big for slot 0")
with open(sys.argv[2],"wb") as f: f.write(image)
print("{0} : {1} bytes, of {2}".format(sys.argv[2],len(image),SLOT))
