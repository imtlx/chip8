#include "audio.hpp"

#include <cstring>
#include <stdexcept>

namespace chip8 {

Audio::Audio() {
	SDL_AudioSpec desired{};
	desired.freq = SAMPLE_RATE;
	desired.format = AUDIO_S16SYS;
	desired.channels = 1;
	desired.samples = 512;
	desired.callback = callback;
	desired.userdata = this;

	device_ = SDL_OpenAudioDevice(
		nullptr,
		0,
		&desired,
		nullptr,
		0
	);

	if (device_ == 0)
		throw std::runtime_error(
			std::string("Audio initialization failed: ") +
			SDL_GetError()
		);

	SDL_PauseAudioDevice(device_, 0);
}

Audio::~Audio() {
	if (device_ != 0)
		SDL_CloseAudioDevice(device_);
}

void Audio::setActive(bool active) noexcept {
	active_.store(active, std::memory_order_relaxed);
}

void Audio::callback(
	void* userdata,
	Uint8* stream,
	int length
) {
	auto* audio = static_cast<Audio*>(userdata);
	audio->generate(stream, length);
}

void Audio::generate(Uint8* stream, int length) {
	auto* buffer = reinterpret_cast<std::int16_t*>(stream);

	const int samples = length / sizeof(std::int16_t);

	if (!active_.load(std::memory_order_relaxed)) {
		std::memset(stream, 0, length);
		phase_ = 0;
		return;
	}

	constexpr std::uint32_t period =
		SAMPLE_RATE / (TONE_FREQ * 2);

	for (int i = 0; i < samples; ++i) {
		buffer[i] =
			((phase_++ / period) % 2)
				? AMPLITUDE
				: -AMPLITUDE;
	}
}

} // namespace chip8

