SHELL := cmd.exe
.SHELLFLAGS := /c
MH := third_party/minhook
CFLAGS := -O2 -std=gnu11 -Wall -Wextra -Werror -Wno-misleading-indentation -mno-avx -I$(MH)/include
MHSRC := $(addprefix $(MH)/src/,buffer.c hook.c trampoline.c hde/hde64.c)
SRC := src/ff2fps.c src/pace.c src/aob.c src/stub.S
DEP := $(SRC) $(MHSRC) src/pace.h src/aob.h src/sites.h Makefile
all: build/ff2fps.asi build/test.exe
$(shell if not exist build mkdir build)
build/ff2fps.asi: $(DEP)
	gcc $(CFLAGS) -s -shared -static -o $@ $(SRC) $(MHSRC) -lwinmm -luser32
# Test build: slows rendering in stages so the fix has something to do on a fast PC.
build/hold.asi: $(DEP) tests/hold.h
	gcc $(CFLAGS) -DTEST_HOLD -shared -static -o $@ $(SRC) $(MHSRC) -lwinmm -luser32
build/test.exe: tests/test.c src/pace.c src/aob.c src/pace.h src/aob.h src/sites.h Makefile
	gcc $(CFLAGS) -o $@ tests/test.c src/pace.c src/aob.c
