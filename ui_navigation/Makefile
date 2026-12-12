CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
menu-preview: main.c navigation.h
	$(CC) $(CFLAGS) $$(pkg-config --cflags sdl2 SDL2_image) main.c -o $@ $$(pkg-config --libs sdl2 SDL2_image)
test: test_navigation.c navigation.h
	$(CC) $(CFLAGS) test_navigation.c -o test_navigation
	./test_navigation
