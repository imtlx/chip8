#include "chip8.hpp"

#include <stdexcept>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iomanip>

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
	cycles_ = 0;
	drawFlag_ = false;
	quit_ = false;

	waitingForKey_ = false;
	waitKey_ = -1;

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

	checkMemory(pc_, 2);

	const std::uint16_t opcode =
		(static_cast<std::uint16_t>(memory_[pc_]) << 8) |
		memory_[pc_ + 1];

	pc_ += 2;
	execute(opcode);
	++cycles_;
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
		case 0x00E0:
			display_.fill(0);
			drawFlag_ = true;
			break;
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

	case 0x6000: v_[x] = nn; break;

	case 0x7000:
		v_[x] = static_cast<std::uint8_t>(v_[x] + nn);
		break;

	case 0x8000: {
		const std::uint8_t vx = v_[x];
		const std::uint8_t vy = v_[y];

		std::uint8_t result = 0;
		std::uint8_t flag = 0;

		switch (n) {
		case 0x0: result = vy; break;
		case 0x1: result = vx | vy; flag = 0; break;
		case 0x2: result = vx & vy; flag = 0; break;
		case 0x3: result = vx ^ vy; flag = 0; break;
		case 0x4: {
			const std::uint16_t sum =
				static_cast<std::uint16_t>(vx) +
				static_cast<std::uint16_t>(vy);
			result = static_cast<std::uint8_t>(sum & 0xFF);
			flag = (sum > 0xFF) ? 1 : 0;
			break;
		}
		case 0x5:
			result = static_cast<std::uint8_t>(vx - vy);
			flag = (vx >= vy) ? 1 : 0;
			break;
		case 0x6:
			result = vy >> 1;
			flag = vy & 0x01;
			break;
		case 0x7:
			result = static_cast<std::uint8_t>(vy - vx);
			flag = (vy >= vx) ? 1 : 0;
			break;
		case 0xE:
			result = static_cast<std::uint8_t>(vy << 1);
			flag = (vy >> 7) & 0x01;
			break;
		default:
			throw std::runtime_error("Invalid 8XYN opcode");
		}
		v_[x] = result;
		if (n == 0x1 || n == 0x2 || n == 0x3 ||
			n == 0x4 || n == 0x5 || n == 0x6 ||
			n == 0x7 || n == 0xE)
			v_[0xF] = flag;
		break;
	}

	case 0x9000:
		if (n != 0) throw std::runtime_error("Invalid 9XYN opcode");
		if (v_[x] != v_[y]) pc_ += 2;
		break;

	case 0xA000: i_ = nnn; break;

	case 0xB000:
		pc_ = static_cast<std::uint16_t>(nnn + v_[0]);
		break;

	case 0xC000: {
		std::uniform_int_distribution<unsigned> dist(0, 255);
		v_[x] = static_cast<uint8_t>(dist(rng_)) & nn;
		break;
	}

	case 0xD000: {
		const std::uint8_t px = v_[x] % SCREEN_WIDTH;
		const std::uint8_t py = v_[y] % SCREEN_HEIGHT;

		v_[0xF] = 0;

		checkMemory(i_, n);

		for (std::uint8_t row = 0; row < n; ++row) {
			const std::uint8_t sprite = memory_[i_ + row];
			for (std::uint8_t col = 0; col < 8; ++col) {
				if (!(sprite & (0x80 >> col))) continue;
				const std::size_t screenX = px + col;
				const std::size_t screenY = py + row;
				if (screenX >= SCREEN_WIDTH ||
					screenY >= SCREEN_HEIGHT) {
					continue;
				}
				const std::size_t index = screenY * SCREEN_WIDTH + screenX;
				if (display_[index]) v_[0xF] = 1;
				display_[index] ^= 1;
			}
		}

		drawFlag_ = true;
		break;
	}

	case 0xE000:
		switch (nn) {
		case 0x9E:
			if (keypad_[v_[x] & 0x0F]) pc_ += 2;
			break;
		case 0xA1:
			if (!keypad_[v_[x] & 0x0F]) pc_ += 2;
			break;
		default: throw std::runtime_error("Invalid EXNN opcode");
		}
		break;

	case 0xF000:
		switch (nn) {
		case 0x07: v_[x] = delayTimer_; break;
		case 0x0A:
			if (!waitingForKey_) {
				waitingForKey_ = true;
				waitKey_ = -1;
				pc_ -= 2;
			}
			else if (waitKey_ == -1) {
				for (int k = 0; k < 16; ++k) {
					if (keypad_[k]) {
						waitKey_ = k;
						break;
					}
				}
				pc_ -= 2;
			}
			else {
				if (!keypad_[waitKey_]) {
					v_[x] = static_cast<std::uint8_t>(waitKey_);
					waitKey_ = -1;
					waitingForKey_ = false;
				}
				else pc_ -= 2;
			}
			break;

		case 0x15: delayTimer_ = v_[x]; break;
		case 0x18: soundTimer_ = v_[x]; break;
		case 0x1E: i_ = static_cast<std::uint16_t>(i_ + v_[x]); break;
		case 0x29: i_ = FONT_ADDRESS + (v_[x] & 0x0F) * 5; break;
		case 0x33:
			checkMemory(i_, 3);
			memory_[i_] = v_[x] / 100;
			memory_[i_ + 1] = (v_[x] / 10) % 10;
			memory_[i_ + 2] = v_[x] % 10;
			break;
		case 0x55:
			checkMemory(i_, x + 1);
			for (std::uint8_t j = 0; j <= x; ++j)
				memory_[i_ + j] = v_[j];
			i_ += x + 1;
			break;
		case 0x65:
			checkMemory(i_, x + 1);
			for (std::uint8_t j = 0; j <= x; ++j)
				v_[j] = memory_[i_ + j];
			i_ += x + 1;
			break;

		default: throw std::runtime_error("Invalid FXNN opcode");
		}
		break;

	default: throw std::runtime_error("Unknown CHIP-8 opcode");
	}
}

void Chip8::dumpState() const {
	std::uint16_t nextOpcode = 0;

	if (pc_ < MEMORY_SIZE - 1) {
		nextOpcode =
			(static_cast<std::uint16_t>(memory_[pc_]) << 8) |
			memory_[pc_ + 1];
	}

	std::cout
		<< "\n=== CHIP-8 STATE ===\n"
		<< "Cycles: " << cycles_
		<< " | PC: 0x" << std::hex << pc_
		<< " | Next: 0x" << nextOpcode
		<< " | I: 0x" << i_
		<< std::dec
		<< " | SP: " << static_cast<int>(sp_)
		<< " | DT: " << static_cast<int>(delayTimer_)
		<< " | ST: " << static_cast<int>(soundTimer_)
		<< '\n';

	for (int j = 0; j < 16; ++j) {
		std::cout
			<< "V" << std::hex << j << ":"
			<< std::setw(2) << std::setfill('0')
			<< static_cast<int>(v_[j]) << "  ";

		if (j == 7 || j == 15)
			std::cout << '\n';
	}

	std::cout << std::dec;
}

void Chip8::updateTimers() {
	if (delayTimer_ > 0) --delayTimer_;
	if (soundTimer_ > 0) --soundTimer_;
}

void Chip8::setKey(std::uint8_t key, bool pressed) {
	if (key >= 16) return;
	keypad_[key] = pressed;
}

void Chip8::checkMemory(
	std::uint32_t address,
	std::size_t length
) const {
	if (address > MEMORY_SIZE ||
		length > MEMORY_SIZE - address) {
		throw std::runtime_error(
			"Memory access out of bounds"
		);
	}
}

std::uint8_t Chip8::fetchByte(std::uint16_t address) const {
	checkMemory(address);
	return memory_[address];
}

const Chip8::Display& Chip8::getDisplay() const noexcept { return display_; }
bool Chip8::shouldDraw() const noexcept { return drawFlag_; }
void Chip8::clearDrawFlag() noexcept { drawFlag_ = false; }
std::uint8_t Chip8::getSoundTimer() const noexcept { return soundTimer_; }
bool Chip8::shouldQuit() const noexcept { return quit_; }

} // namespace chip8
