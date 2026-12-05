# chip8

CHIP-8 emulator in C++17 using SDL2

## Build

```sh
make
```

## Usage

```sh
./chip8 [-p] [--fg RRGGBB] [--bg RRGGBB] <rom.ch8>
```

Options:
- `-p` start paused
- `--fg RRGGBB` foreground color
- `--bg RRGGBB` background color

Controls:

| Key | Action |
| --- | --- |
| F1 | Pause / Resume |
| F2 | Execute one instruction |
| F3 | Dump CPU state |
| Escape | Exit |

CHIP-8 keyboard mapping:
```
CHIP-8       Keyboard
1 2 3 C      1 2 3 4
4 5 6 D      Q W E R
7 8 9 E      A S D F
A 0 B F      Z X C V
```

## Compatibility
Tested with [Timendus CHIP-8 Test Suite](https://github.com/Timendus/chip8-test-suite):
- VF Reset : ON
- Memory : ON
- Display Wait : ON
- Clipping : ON
- Shifting : OFF
- Jumping : OFF

## Requirements
- C++17 compiler (`g++`)
- SDL2
- GNU Make

