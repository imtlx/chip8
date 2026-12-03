#include "chip8.hpp"
#include "display.hpp"
#include "audio.hpp"
#include "frontend.hpp"

#include <SDL2/SDL.h>
#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "Usage: " << argv[0] << " <rom.ch8>\n";
		return 2;
	}
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
		std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
		return 1;
	}

	try {
		chip8::Chip8 emulator;
		emulator.loadRom(argv[1]);

		chip8::Display display({255,255,255}, {0,0,0});
		chip8::Audio audio;
		chip8::Frontend frontend(emulator, display, audio, true);
		frontend.run();
	} catch (const std::exception& e) {
		std::cerr << "Error: " << e.what() << '\n';
		SDL_Quit();
		return 1;
	}

	SDL_Quit();
	return 0;
}

