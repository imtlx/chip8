#include "chip8.hpp"

#include <stdexcept>
#include <algorithm>
#include <fstream>

namespace chip8 {

Chip8::Chip8()
	: rng_(std::random_device{}()) {
	reset();
}

void Chip8::reset() {
	memory_.fill(0);
	v_.fill(0);
	stack_.fill(0);
	keypad_.fill(false);
	display_.fill(0);

	i_ = 0;
	pc_ = START_ADDRESS;
	sp_ = 0;
	delayTimer_ = 0;
	soundTimer_ = 0;
	drawFlag_ = false;
	quit_ = false;

	std::copy(
		FONTSET.begin(),
		FONTSET.end(),
		memory_.begin() + FONT_ADDRESS
	);
}

void Chip8::loadRom(const std::string& filename) {
	std::ifstream file(filename, std::ios::binary);

	if (!file) {
		throw std::runtime_error(
			"Cannot open ROM: " + filename
		);
	}

	file.seekg(0, std::ios::end);
	const auto size = file.tellg();

	if (size <= 0 ||
		static_cast<std::uint64_t>(size) > ROM_MAX_SIZE) {
		throw std::runtime_error(
			"Invalid ROM size. Maximum size is 3584 bytes"
		);
	}

	file.seekg(0, std::ios::beg);
	reset();

	file.read(
		reinterpret_cast<char*>(memory_.data() + START_ADDRESS),
		static_cast<std::streamsize>(size)
	);

	if (!file || file.gcount() != size)
		throw std::runtime_error("Failed to read ROM");
}

void Chip8::cycle() {
	if (quit_) return;

	const std::uint16_t opcode =
		(static_cast<std::uint16_t>(memory_[pc_]) << 8) |
		memory_[pc_ + 1];

	pc_ += 2;
	execute(opcode);
}

void Chip8::execute(std::uint16_t opcode) {
	const std::uint8_t x = (opcode >> 8) & 0x0F;
	const std::uint8_t y = (opcode >> 4) & 0x0F;
	const std::uint8_t n = opcode & 0x0F;
	const std::uint8_t nn = opcode & 0xFF;
	const std::uint16_t nnn = opcode & 0x0FFF;

	switch (opcode & 0xF000) {
	case 0x0000:
		switch (opcode) {
		case 0x00EE:
			if (sp_ == 0) throw std::runtime_error("Stack underflow");
			pc_ = stack_[--sp_];
			break;
		default: throw std::runtime_error("Unsupported instruction");
		}
		break;

	case 0x1000: pc_ = nnn; break;

	case 0x2000:
		if (sp_ >= STACK_SIZE) throw std::runtime_error("Stack overflow");
		stack_[sp_++] = pc_;
		pc_ = nnn;
		break;

	case 0x3000: if (v_[x] == nn) pc_ += 2; break;

	case 0x4000: if (v_[x] != nn) pc_ += 2; break;

	case 0x5000:
		if (n != 0) throw std::runtime_error("Invalid 5XYN opcode.");
		if (v_[x] == v_[y]) pc_ += 2;
		break;

	case 0x9000:
		if (n != 0) throw std::runtime_error("Invalid 9XYN opcode.");
		if (v_[x] != v_[y]) pc_ += 2;
		break;

	default: throw std::runtime_error("Unknown CHIP-8 opcode.");
	}
}

void Chip8::updateTimers() {
	if (delayTimer_ > 0) --delayTimer_;
	if (soundTimer_ > 0) --soundTimer_;
}

void Chip8::setKey(std::uint8_t key, bool pressed) {
	if (key >= 16) return;
	keypad_[key] = pressed;
}

const Chip8::Display& Chip8::getDisplay() const noexcept { return display_; }
bool Chip8::shouldDraw() const noexcept { return drawFlag_; }
void Chip8::clearDrawFlag() noexcept { drawFlag_ = false; }
std::uint8_t Chip8::getSoundTimer() const noexcept { return soundTimer_; }
bool Chip8::shouldQuit() const noexcept { return quit_; }

} // namespace chip8
