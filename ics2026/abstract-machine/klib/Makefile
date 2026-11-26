NAME = klib
SRCS = $(shell find src/ -name "*.c")
include $(AM_HOME)/Makefile

# Native normally resolves these functions from the host libc.  Rebuild the
# two objects on every native test run so NATIVE_USE_KLIB can be toggled
# without leaving stale objects compiled in the opposite mode.
ifeq ($(ARCH),native)
$(DST_DIR)/src/string.o $(DST_DIR)/src/stdio.o: force
ifeq ($(NATIVE_USE_KLIB),1)
$(DST_DIR)/src/string.o $(DST_DIR)/src/stdio.o: CFLAGS += -D__NATIVE_USE_KLIB__
endif
endif
