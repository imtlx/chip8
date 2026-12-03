#include "display.hpp"

#include <SDL2/SDL.h>
#include <exception>
#include <iostream>

int main() {
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
		return 1;
	}

	try {
		chip8::Display display;
		display.clear();

		bool running = true;
		SDL_Event event;
		while (running) {
			while (SDL_PollEvent(&event)) {
				if (event.type == SDL_QUIT) {
					running = false;
				}
			}
			SDL_Delay(16);
		}
	} catch (const std::exception& e) {
		std::cerr << "Error: " << e.what() << '\n';
		SDL_Quit();
		return 1;
	}

	SDL_Quit();
	return 0;
}

