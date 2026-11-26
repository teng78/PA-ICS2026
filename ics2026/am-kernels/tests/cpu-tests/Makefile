.PHONY: all run gdb clean latest $(ALL)

RESULT = .result
$(shell > $(RESULT))

COLOR_RED   = \033[1;31m
COLOR_GREEN = \033[1;32m
COLOR_NONE  = \033[0m

ALL = $(basename $(notdir $(shell find tests/. -name "*.c")))

all: $(addprefix Makefile., $(ALL))
	@echo "test list [$(words $(ALL)) item(s)]:" $(ALL)

$(ALL): %: Makefile.%

Makefile.%: tests/%.c latest
	@/bin/echo -e "NAME = $*\nSRCS = $<\ninclude $${AM_HOME}/Makefile" > $@
	@if $(MAKE) -s -f $@ ARCH=$(ARCH) image; then \
		if $(MAKE) -s -f $@ ARCH=$(ARCH) run; then \
			printf "[%14s] PASS\n" $* >> $(RESULT); \
		else \
			printf "[%14s] RUN-FAIL\n" $* >> $(RESULT); \
		fi; \
	else \
		printf "[%14s] COMPILE-FAIL\n" $* >> $(RESULT); \
	fi
	-@rm -f Makefile.$*

run: all
	@cat $(RESULT)
	@awk '\
		/\] PASS$$/ { pass++; total++; next } \
		/\] COMPILE-FAIL$$/ { compile_fail++; fail++; total++; next } \
		/\] RUN-FAIL$$/ { run_fail++; fail++; total++; next } \
		END { \
			printf "summary: total=%d pass=%d fail=%d skip=0 compile_fail=%d run_fail=%d\n", total, pass, fail, compile_fail, run_fail; \
			if (fail > 0) exit 1; \
		}' $(RESULT); status=$$?; rm -f $(RESULT); exit $$status

gdb: all

clean:
	rm -rf Makefile.* build/

latest:
