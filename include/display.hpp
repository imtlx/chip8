#ifndef DISPLAY_HPP
#define DISPLAY_HPP

#include <SDL2/SDL.h>
#include <array>
#include <cstdint>
#include <memory>

namespace chip8 {

constexpr std::size_t SCREEN_WIDTH = 64;
constexpr std::size_t SCREEN_HEIGHT = 32;

struct Color {
	std::uint8_t r = 0;
	std::uint8_t g = 0;
	std::uint8_t b = 0;
};

class Display {
public:
	using PixelBuffer = std::array<std::uint8_t, SCREEN_WIDTH * SCREEN_HEIGHT>;
	Display(Color fg = {255, 255, 255}, Color bg = {0, 0, 0});
	~Display() = default;

	Display(const Display&) = delete;
	Display& operator=(const Display&) = delete;

	void render(const PixelBuffer& pixels);
	void clear();

private:
	struct WindowDeleter {
		void operator()(SDL_Window* ptr) const {
			SDL_DestroyWindow(ptr);
		}
	};

	struct RendererDeleter {
		void operator()(SDL_Renderer* ptr) const {
			SDL_DestroyRenderer(ptr);
		}
	};

	using WindowPtr = std::unique_ptr<SDL_Window, WindowDeleter>;
	using RendererPtr = std::unique_ptr<SDL_Renderer, RendererDeleter>;

	WindowPtr window_;
	RendererPtr renderer_;

	Color fg_;
	Color bg_;
};

} // namespace chip8

#endif // DISPLAY_HPP
