HAS_NAVY = 1
RAMDISK_FILE = build/ramdisk.img

DEFAULT_PROGRAM ?= /bin/nterm
LAUNCHER ?= /bin/nterm
EXIT_TO_LAUNCHER ?= 1
STRACE ?= 0
SYSTEM_DEMO ?= 1

NAME = nanos-lite
SRCS = $(shell find -L ./src/ -name "*.c" -o -name "*.cpp" -o -name "*.S")
INC_PATH += $(NAVY_HOME)/libs/libos/src
CFLAGS += -DDEFAULT_PROGRAM=\"$(DEFAULT_PROGRAM)\" \
          -DLAUNCHER=\"$(LAUNCHER)\" -DEXIT_TO_LAUNCHER=$(EXIT_TO_LAUNCHER) \
          -DCONFIG_STRACE=$(STRACE) -DSYSTEM_DEMO=$(SYSTEM_DEMO)
include $(AM_HOME)/Makefile

ifeq ($(ARCH),native)
ISA = am_native
else
INC_PATH += include $(NAVY_HOME)/libs/libc/include
endif

./src/resources.S: $(RAMDISK_FILE)
	@touch $@

ifeq ($(HAS_NAVY),)
files = $(RAMDISK_FILE) src/files.h src/syscall.h
# create an empty file if it does not exist
$(foreach f,$(files),$(if $(wildcard $f),, $(shell touch $f)))
else

ifeq ($(wildcard $(NAVY_HOME)/libs/libos/src/syscall.h),)
  $(error $$NAVY_HOME must be a Navy-apps repo)
endif

update:
	$(MAKE) -s -C $(NAVY_HOME) ISA=$(ISA) ramdisk
	@ln -sf $(NAVY_HOME)/build/ramdisk.img $(RAMDISK_FILE)
	@ln -sf $(NAVY_HOME)/build/ramdisk.h src/files.h
	@ln -sf $(NAVY_HOME)/libs/libos/src/syscall.h src/syscall.h

.PHONY: update
endif
