cd vendor/raylib/src
make -B PLATFORM=PLATFORM_DESKTOP CUSTOM_CFLAGS=-finstrument-functions
mv libraylib.a ../../../build/libraylib.a
