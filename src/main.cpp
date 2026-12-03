#include <SDL2/SDL.h>


#include <array>
#include <cstdint>
#include <iostream>

int main() {
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
		return 1;
	}

	constexpr int WIDTH = 64;
	constexpr int HEIGHT = 32;
	constexpr int SCALE = 16;

	SDL_Window* window = SDL_CreateWindow(
		"CHIP-8",
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		WIDTH * SCALE,
		HEIGHT * SCALE,
		SDL_WINDOW_SHOWN
	);

	if (!window) {
		std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
		SDL_Quit();
		return 1;
	}

	SDL_Renderer* r = SDL_CreateRenderer(
		window, -1,
		SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
	);

	if (!r) {
		std::cerr << "Renderer creation failed: " << SDL_GetError() << '\n';
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	std::array<std::uint8_t, WIDTH * HEIGHT> pixels{};
	for (int y = 0; y < HEIGHT; ++y)
		for (int x = 0; x < WIDTH; x++)
			pixels[y * WIDTH + x] = ((x+y) % 2 == 0) ? 1 : 0;

	bool running = true;
	SDL_Event event;

	while (running) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_QUIT) running = false;
		}

		SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
		SDL_RenderClear(r);

		SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
		for (int y = 0; y < HEIGHT; ++y) {
			for (int x = 0; x < WIDTH; x++) {
				if (!pixels[y * WIDTH + x]) continue;
				SDL_Rect rect{x*SCALE, y*SCALE, SCALE, SCALE};
				SDL_RenderFillRect(r, &rect);
			}
		}

		SDL_RenderPresent(r);
		SDL_Delay(16);
	}

	SDL_DestroyRenderer(r);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
