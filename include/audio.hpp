#ifndef AUDIO_HPP
#define AUDIO_HPP

#include <SDL2/SDL.h>
#include <atomic>
#include <cstdint>

namespace chip8 {

class Audio {
public:
	Audio();
	~Audio();

	Audio(const Audio&) = delete;
	Audio& operator=(const Audio&) = delete;

	void setActive(bool active) noexcept;

private:
	static void callback(
		void* userdata,
		Uint8* stream,
		int length
	);

	void generate(Uint8* stream, int length);

	SDL_AudioDeviceID device_ = 0;
	std::atomic<bool> active_{false};

	std::uint32_t phase_ = 0;

	static constexpr int SAMPLE_RATE = 44100;
	static constexpr int TONE_FREQ = 440;
	static constexpr std::int16_t AMPLITUDE = 3000;
};

} // namespace chip8

#endif // AUDIO_HPP

