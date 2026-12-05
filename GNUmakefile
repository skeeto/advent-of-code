# Each program is one translation unit: library, platform layer, and the
# day's source, force-included in that order into an empty main file.
#   $ make                    # every day, debug build
#   $ make 2015/01/solve      # one day
#   $ make CFLAGS=-O2         # release
#   $ make CC=clang

.SUFFIXES:

CC      = cc
PLT     = linux_arm64
CFLAGS  = -g3 -O1 -Wall -Wextra -Wconversion -Wno-sign-conversion \
          -Wno-unused-function -fsanitize=undefined -fsanitize-trap
BASE    = -std=c++20 -ffreestanding -fno-exceptions -fno-rtti \
          -fno-threadsafe-statics -fno-asynchronous-unwind-tables \
          -fno-stack-protector -static -nostdlib
LDFLAGS =
LDLIBS  =

SOLVERS = $(patsubst %.cc,%,$(wildcard [0-9][0-9][0-9][0-9]/[0-9][0-9]/solve.cc))
GENS    = $(patsubst %/generator.cc,%/generate,\
          $(wildcard [0-9][0-9][0-9][0-9]/[0-9][0-9]/generator.cc))

all: $(SOLVERS) $(GENS)

%/solve: %/solve.cc utils.cc solve_$(PLT).cc $(PLT).cc
	$(CC) $(BASE) $(CFLAGS) $(LDFLAGS) -include utils.cc \
	    -include solve_$(PLT).cc -include $< -o $@ -x c++ /dev/null $(LDLIBS)

%/generate: %/generator.cc utils.cc generate_$(PLT).cc $(PLT).cc
	$(CC) $(BASE) $(CFLAGS) $(LDFLAGS) -include utils.cc \
	    -include generate_$(PLT).cc -include $< -o $@ -x c++ /dev/null $(LDLIBS)

clean:
	rm -f $(SOLVERS) $(GENS)

.PHONY: all clean
