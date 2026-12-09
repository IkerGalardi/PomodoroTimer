OBJ=build/main.o build/raygui.o build/ini.o build/spscqueue.o build/profiler.o
DEP=build/main.d build/raygui.d build/ini.d


CFLAGS=-Wall -Wextra -Ivendor/raylib/src -Ivendor/raygui/ -Ivendor/inih -MMD -O2 -finstrument-functions -ggdb
LDFLAGS=-Lbuild/ -lraylib -ggdb

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
	include linux.mk
endif
ifeq ($(UNAME_S),Darwin)
	include macos.mk
endif

all: PomodoroTimer

PomodoroTimer: $(OBJ) build/libraylib.a
	$(CC) $(OBJ) -o $@  $(LDFLAGS)

build/%.o: src/%.c
	$(CC) -c $(CFLAGS) -o $@ $<

build/ini.o: vendor/inih/ini.c
	$(CC) -c $(CFLAGS) -o $@ $<

build/%.o: vendor/raygui/%.c
	$(CC) -c $(CFLAGS) -o $@ $<

build/libraylib.a:
	sh scripts/prepare_raylib.sh

run: PomodoroTimer
	./PomodoroTimer

clean:
	rm -f build/*.o build/*.d

cleanall:
	rm build/*.o build/*.d build/libraylib.a

-include $(DEP)

icon.icns: res/icon.png
	vendor/png_to_icns/png_to_icns.sh -i res/icon.png

install_macos: PomodoroTimer icon.icns
	rm -rf $(HOME)/Applications/PomodoroTimer.app
	mkdir -p $(HOME)/Applications/PomodoroTimer.app
	mkdir -p $(HOME)/Applications/PomodoroTimer.app/Contents
	mkdir -p $(HOME)/Applications/PomodoroTimer.app/Contents/MacOS
	mkdir -p $(HOME)/Applications/PomodoroTimer.app/Contents/Resources
	cp res/Info.plist $(HOME)/Applications/PomodoroTimer.app/Contents/
	cp PomodoroTimer $(HOME)/Applications/PomodoroTimer.app/Contents/MacOS
	cp res/ring.mp3 $(HOME)/Applications/PomodoroTimer.app/Contents/Resources
	cp res/noise.mp3 $(HOME)/Applications/PomodoroTimer.app/Contents/Resources
	cp res/config.ini $(HOME)/Applications/PomodoroTimer.app/Contents/Resources
	cp icon.icns $(HOME)/Applications/PomodoroTimer.app/Contents/Resources
