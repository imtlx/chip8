#ifndef FRONTEND_HPP
#define FRONTEND_HPP

#include "chip8.hpp"
#include "display.hpp"
#include "audio.hpp"

#include <SDL2/SDL.h>

namespace chip8 {

class Frontend {
public:
	Frontend(Chip8& emulator, Display& display, Audio& audio, bool startPaused_);
	void run();
private:
	Chip8& emulator_;
	Display& display_;
	Audio& audio_;
	bool running_ = true;
	bool paused_ = false;

	void handleEvents();
	void executeFrame();
	void executeStep();

	static int mapKey(SDL_Scancode key);
};

} //namespace chip8

#endif // FRONTEND_HPP
