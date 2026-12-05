#include "frontend.hpp"

#include <exception>
#include <iostream>
#include <algorithm>

namespace chip8 {

namespace {
constexpr double FRAME_TIME = 1000. / 60.;
constexpr int CYCLES_PER_FRAME = 15;
}

Frontend::Frontend(Chip8& emulator, Display& display, Audio& audio, bool startPaused)
	: emulator_(emulator),
	display_(display),
	audio_(audio),
	paused_(startPaused) {
}

int Frontend::mapKey(SDL_Scancode key) {
	switch (key) {
	case SDL_SCANCODE_X: return 0x0;
	case SDL_SCANCODE_1: return 0x1;
	case SDL_SCANCODE_2: return 0x2;
	case SDL_SCANCODE_3: return 0x3;

	case SDL_SCANCODE_Q: return 0x4;
	case SDL_SCANCODE_W: return 0x5;
	case SDL_SCANCODE_E: return 0x6;
	case SDL_SCANCODE_A: return 0x7;

	case SDL_SCANCODE_S: return 0x8;
	case SDL_SCANCODE_D: return 0x9;
	case SDL_SCANCODE_Z: return 0xA;
	case SDL_SCANCODE_C: return 0xB;

	case SDL_SCANCODE_4: return 0xC;
	case SDL_SCANCODE_R: return 0xD;
	case SDL_SCANCODE_F: return 0xE;
	case SDL_SCANCODE_V: return 0xF;

	default: return -1;
	}
}

void Frontend::handleEvents() {
	SDL_Event event;

	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) {
			running_ = false;
			continue;
		}

		if (event.type != SDL_KEYDOWN && event.type != SDL_KEYUP)
			continue;

		const bool pressed = event.type == SDL_KEYDOWN;
		if (event.key.repeat) continue;
		if (pressed && event.key.keysym.sym == SDLK_ESCAPE) {
			running_ = false;
			continue;
		}

		const int key = mapKey(event.key.keysym.scancode);
		if (key >= 0) {
			emulator_.setKey(
				static_cast<std::uint8_t>(key),
				pressed
			);
		}

		if (!pressed) continue;
		switch (event.key.keysym.sym) {
		case SDLK_F1:
			paused_ = !paused_;
			std::cout << (paused_ ? "[PAUSED]\n" : "[RESUMED]\n");
			break;
		case SDLK_F2:
			if (paused_) executeStep();
			break;
		case SDLK_F3:
			emulator_.dumpState();
			break;
		}
	}
}

void Frontend::executeStep() {
	try {
		emulator_.clearDrawFlag();
		emulator_.cycle();
		emulator_.dumpState();

		if (emulator_.shouldDraw()) {
			display_.render(emulator_.getDisplay());
			emulator_.clearDrawFlag();
		}

		display_.render(emulator_.getDisplay());

	} catch (const std::exception& e) {
		std::cerr << "Emulation error: "
				  << e.what() << '\n';
		running_ = false;
	}
}

void Frontend::executeFrame() {
	emulator_.clearDrawFlag();

	try {
		for (int i = 0; i < CYCLES_PER_FRAME; ++i) {
			emulator_.cycle();
			if (emulator_.shouldDraw() ||
				emulator_.shouldQuit()) {
				break;
			}
		}

		emulator_.updateTimers();
		audio_.setActive(emulator_.getSoundTimer() > 0);

	} catch (const std::exception& e) {
		std::cerr << "Emulation error: " << e.what() << '\n';
		running_ = false;
	}
}

void Frontend::run() {
	if (paused_) {
		std::cout << "[STARTED PAUSED]\n";
		emulator_.dumpState();
	}

	double lastTime = SDL_GetTicks();
	double accumulator = 0.0;

	while (running_ && !emulator_.shouldQuit()) {
		handleEvents();

		const double now = SDL_GetTicks();
		const double delta = std::min(now - lastTime, 250.);
		lastTime = now;

		if (!paused_) {
			accumulator += delta;

			while (accumulator >= FRAME_TIME) {
				executeFrame();
				accumulator -= FRAME_TIME;

				if (!running_)
					break;
			}
		}

		display_.render(emulator_.getDisplay());
		SDL_Delay(1);
	}

	audio_.setActive(false);
}

} //namespace chip8

