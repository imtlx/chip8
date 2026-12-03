#include "chip8.hpp"
#include "display.hpp"
#include "audio.hpp"
#include "frontend.hpp"

#include <SDL2/SDL.h>
#include <cctype>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

struct SDLGuard {
	SDLGuard() {
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0)
			throw std::runtime_error(
				std::string("SDL initialization failed: ") +
				SDL_GetError()
			);
	}
	~SDLGuard() {
		SDL_Quit();
	}
	SDLGuard(const SDLGuard&) = delete;
	SDLGuard& operator=(const SDLGuard&) = delete;
};

chip8::Color parseColor(const std::string& value) {
	std::string hex = value;

	if (!hex.empty() && hex[0] == '#')
		hex.erase(0, 1);

	if (hex.size() != 6)
		throw std::runtime_error(
			"Color must contain exactly 6 hexadecimal digits"
		);

	for (char c : hex)
		if (!std::isxdigit(static_cast<unsigned char>(c)))
			throw std::runtime_error("Invalid hexadecimal color");

	const unsigned int rgb = std::stoul(hex, nullptr, 16);

	return {
		static_cast<std::uint8_t>((rgb >> 16) & 0xFF),
		static_cast<std::uint8_t>((rgb >> 8) & 0xFF),
		static_cast<std::uint8_t>(rgb & 0xFF)
	};
}

void printUsage(const char* program) {
	std::cout
		<< "Usage: " << program
		<< " [-p] [--fg RRGGBB] [--bg RRGGBB] <rom.ch8>\n\n"
		<< "Options:\n"
		<< "  -p             Start paused\n"
		<< "  --fg RRGGBB    Foreground color\n"
		<< "  --bg RRGGBB    Background color\n";
}

} // namespace

int main(int argc, char* argv[]) {
	bool paused = false;
	chip8::Color fg{255, 255, 255};
	chip8::Color bg{0, 0, 0};
	std::string romPath;

	try {
		for (int i = 1; i < argc; ++i) {
			const std::string arg = argv[i];

			if (arg == "-p")
				paused = true;
			else if (arg == "--fg" || arg == "--bg") {
				if (i + 1 >= argc)
					throw std::runtime_error(
						"Missing color value for " + arg
					);

				const chip8::Color color = parseColor(argv[++i]);

				if (arg == "--fg") fg = color;
				else bg = color;
			}
			else if (!arg.empty() && arg[0] == '-')
				throw std::runtime_error(
					"Unknown option: " + arg
				);
			else if (romPath.empty()) romPath = arg;
			else throw std::runtime_error(
				"Only one ROM file can be specified."
			);
		}

		if (romPath.empty()) {
			printUsage(argv[0]);
			return 2;
		}

		chip8::Chip8 emulator;
		emulator.loadRom(romPath);

		SDLGuard sdl;

		chip8::Display display(fg, bg);
		chip8::Audio audio;

		chip8::Frontend frontend(
			emulator,
			display,
			audio,
			paused
		);

		frontend.run();
	} catch (const std::exception& e) {
		std::cerr << "Error: " << e.what() << '\n';
		SDL_Quit();
		return 1;
	}

	SDL_Quit();
	return 0;
}

