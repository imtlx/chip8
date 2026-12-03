#ifndef CHIP8_HPP
#define CHIP8_HPP

#include <array>
#include <cstdint>
#include <random>
#include <string>

namespace chip8 {

constexpr std::size_t MEMORY_SIZE = 4096;
constexpr std::size_t SCREEN_WIDTH = 64;
constexpr std::size_t SCREEN_HEIGHT = 32;
constexpr std::size_t STACK_SIZE = 16;
constexpr std::uint16_t START_ADDRESS = 0x200;
constexpr std::uint16_t FONT_ADDRESS = 0x050;
constexpr std::size_t ROM_MAX_SIZE = MEMORY_SIZE - START_ADDRESS;

class Chip8 {
public:
	using Memory = std::array<std::uint8_t, MEMORY_SIZE>;
	using Registers = std::array<std::uint8_t, 16>;
	using Stack = std::array<std::uint16_t, STACK_SIZE>;
	using Keypad = std::array<bool, 16>;
	using Display = std::array<std::uint8_t, SCREEN_WIDTH * SCREEN_HEIGHT>;

	Chip8();

	void reset();
	void loadRom(const std::string& filename);
	void cycle();
	void updateTimers();
	void setKey(std::uint8_t key, bool pressed);
	void dumpState() const;

	const Display& getDisplay() const noexcept;
	bool shouldDraw() const noexcept;
	void clearDrawFlag() noexcept;
	std::uint8_t getSoundTimer() const noexcept;
	bool shouldQuit() const noexcept;

private:
	Memory memory_{};
	Registers v_{};
	Stack stack_{};
	Keypad keypad_{};
	Display display_{};

	std::uint16_t i_ = 0;
	std::uint16_t pc_ = START_ADDRESS;
	std::uint8_t sp_ = 0;
	std::uint8_t delayTimer_ = 0;
	std::uint8_t soundTimer_ = 0;
	std::uint64_t cycles_ = 0;

	bool drawFlag_ = false;
	bool quit_ = false;

	bool waitingForKey_ = false;
	int waitKey_ = -1;

	std::mt19937 rng_;

	void execute(std::uint16_t opcode);

	void checkMemory(std::uint32_t address, std::size_t length = 1) const;
	std::uint8_t fetchByte(std::uint16_t address) const;

	static constexpr std::array<std::uint8_t, 80> FONTSET = {
		0xF0, 0x90, 0x90, 0x90, 0xF0,
		0x20, 0x60, 0x20, 0x20, 0x70,
		0xF0, 0x10, 0xF0, 0x80, 0xF0,
		0xF0, 0x10, 0xF0, 0x10, 0xF0,
		0x90, 0x90, 0xF0, 0x10, 0x10,
		0xF0, 0x80, 0xF0, 0x10, 0xF0,
		0xF0, 0x80, 0xF0, 0x90, 0xF0,
		0xF0, 0x10, 0x20, 0x40, 0x40,
		0xF0, 0x90, 0xF0, 0x90, 0xF0,
		0xF0, 0x90, 0xF0, 0x10, 0xF0,
		0xF0, 0x90, 0xF0, 0x90, 0x90,
		0xE0, 0x90, 0xE0, 0x90, 0xE0,
		0xF0, 0x80, 0x80, 0x80, 0xF0,
		0xE0, 0x90, 0x90, 0x90, 0xE0,
		0xF0, 0x80, 0xF0, 0x80, 0xF0,
		0xF0, 0x80, 0xF0, 0x80, 0x80
	};
};

} // namespace chip8

#endif // CHIP8_HPP
