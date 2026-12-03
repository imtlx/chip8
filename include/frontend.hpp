#ifndef FRONTEND_HPP
#define FRONTEND_HPP

#include "chip8.hpp"
#include "display.hpp"

#include <SDL2/SDL.h>

namespace chip8 {

class Frontend {
public:
	Frontend(Chip8& emulator, Display& display);
	void run();
private:
	Chip8& emulator_;
	Display& display_;
	bool running_ = true;

	void handleEvents();
	void executeFrame();

	static int mapKey(SDL_Scancode key);
};

} //namespace chip8

#endif // FRONTEND_HPP
