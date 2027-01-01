include ../environment/system.make
APPNAME = loader
include $(BUILDENVDIR)board.make
include $(BUILDENVDIR)emulator.make
#
#       "make run" shows it on the PC, with a pretend card and slots in source/runtime/storage.
#
run: storage
.PHONY: storage
storage:
	mkdir -p $(ROOTDIR)runtime/storage && python3 $(ROOTDIR)scripts/pretend.py $(ROOTDIR)runtime/storage
