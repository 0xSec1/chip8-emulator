CFLAGS= -Wall -Wextra -Werror
all:
	g++ ./src/*.cpp -o chip8 $(CFLAGS) `sdl2-config --cflags --libs`
