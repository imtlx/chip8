#include "display.hpp"

#include <stdexcept>
#include <string>

namespace chip8 {

namespace {
constexpr int SCALE = 16;
}

Display::Display(Color fg, Color bg)
	: fg_(fg),
	  bg_(bg) {

	window_.reset(SDL_CreateWindow(
		"CHIP-8",
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		SCREEN_WIDTH * SCALE,
		SCREEN_HEIGHT * SCALE,
		SDL_WINDOW_SHOWN
	));

	if (!window_)
		throw std::runtime_error(
			std::string("Window creation failed: ") + SDL_GetError()
		);

	renderer_.reset(SDL_CreateRenderer(
		window_.get(),
		-1,
		SDL_RENDERER_ACCELERATED |
		SDL_RENDERER_PRESENTVSYNC
	));

	if (!renderer_)
		throw std::runtime_error(
			std::string("Renderer creation failed: ") + SDL_GetError()
		);
}

void Display::clear() {
	SDL_SetRenderDrawColor(
		renderer_.get(),
		bg_.r,
		bg_.g,
		bg_.b,
		255
	);

	SDL_RenderClear(renderer_.get());
	SDL_RenderPresent(renderer_.get());
}

void Display::render(const PixelBuffer& pixels) {
	SDL_SetRenderDrawColor(
		renderer_.get(),
		bg_.r,
		bg_.g,
		bg_.b,
		255
	);

	SDL_RenderClear(renderer_.get());

	SDL_SetRenderDrawColor(
		renderer_.get(),
		fg_.r,
		fg_.g,
		fg_.b,
		255
	);

	for (int y = 0; y < static_cast<int>(SCREEN_HEIGHT); ++y) {
		for (int x = 0; x < static_cast<int>(SCREEN_WIDTH); ++x) {

			const std::size_t idx = y * SCREEN_WIDTH + x;

			if (!pixels[idx]) continue;

			SDL_Rect pixel{
				x * SCALE,
				y * SCALE,
				SCALE,
				SCALE
			};

			SDL_RenderFillRect(renderer_.get(), &pixel);
		}
	}

	SDL_RenderPresent(renderer_.get());
}

} // namespace chip8

