# Pulp Video Game

> [!WARNING]
> The game is still under development; features are incomplete, and builds are unstable.

Pulp is a small, retro style, 2D platformer game written in the C programming language with the [Raylib](raylib.com) framework.

## Prerequisites

- GNU Make
- GCC or MinGW-w64 GCC
- Git, for cloning the repository
- Raylib development files, unless building on Linux with the vendored library

### Linux packages

On Debian or Ubuntu, install the build tools and development libraries with:

```sh
sudo apt-get update
sudo apt-get install build-essential git libasound2-dev libgl1-mesa-dev \
  libx11-dev libxcursor-dev libxi-dev libxrandr-dev
```

## Building

Run the build from the `build` directory.

### Linux

Linux is the primary supported platform. The build uses the vendored Raylib
library, so a system Raylib package is not required.

```sh
cd build
make
./main
```

### Windows

Windows support requires MinGW-w64 GCC and Make. MSYS2 and its `pacman` package
manager are recommended for installing the compiler and Raylib development files.

```sh
cd build
make
./main.exe
```

### Other platforms

Only Linux and Windows are officially supported by the Makefile. macOS,
OpenBSD, DragonFly BSD, and other platforms are not configured and are expected
to require additional changes.

## Controls

### Keyboard

| Key         | Action      |
| ----------- | ----------- |
| A/D         | Walk        |
| Space       | Jump        |
| Escape      | Pause       |
| L-shift     | Dash        |
| Enter       | Select(Menu)|
| W/D         | Move(Menu)  |
| Up/Down     | Move(Menu)  |

### Controller

| Key                | Action      |
| -----------        | ----------- |
| Analogue Left/Right| Walk        |
| D-Pad Left/Right   | Walk        |
| A/X                | Jump        |
| Start              | Pause       |
| B/◯                | Dash        |
| A/X                | Select(Menu)|
| D-Pad Up/down      | Move(Menu)  |
| Analogue Up/Down   | Move(Menu)  |
