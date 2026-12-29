# Build a 64-bit Windows GUI executable on Windows (MinGW-w64) or Linux.
CROSS ?= x86_64-w64-mingw32-
WINCC = $(CROSS)gcc
WINDRES = $(CROSS)windres
HOSTCC ?= cc
FLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
CORE = game.c app.c save.c sound.c
VIEW = art.c board.c pixel.c ui.c
HDR = version.h update.h about.h cJSON.h game.h app.h save.h sound.h pixel.h
PROGRAM = SnakeGrove.exe
.PHONY: all test preview clean
all: $(PROGRAM)
$(PROGRAM): windows.c update.c about.c cJSON.c $(CORE) $(VIEW) $(HDR) resource.o
	$(WINCC) $(FLAGS) -municode -mwindows -static -s -o $@ windows.c update.c about.c cJSON.c $(CORE) $(VIEW) resource.o -lgdi32 -luser32 -lshell32 -lwinmm -lwinhttp -lcrypt32 -lm
resource.o: grove.rc version.h grove.manifest art/grove.ico
	$(WINDRES) grove.rc -O coff -o $@
test: tests/test.c $(CORE) $(VIEW) $(HDR)
	$(HOSTCC) $(FLAGS) -D_POSIX_C_SOURCE=200809L -o grove-tests tests/test.c $(CORE) $(VIEW) -lm
	./grove-tests
preview: tools/preview.c $(CORE) $(VIEW) $(HDR)
	$(HOSTCC) $(FLAGS) -D_POSIX_C_SOURCE=200809L -o grove-preview tools/preview.c $(CORE) $(VIEW) -lm
	./grove-preview > preview.ppm
clean:
	rm -f resource.o $(PROGRAM) grove-tests grove-preview preview.ppm
