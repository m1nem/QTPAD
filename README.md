# QtPad — Virtual Xbox 360 Controller

QtPad is a lightweight Qt5 desktop application for Linux that exposes a full interactive on-screen **Xbox 360 controller** backed by Linux `uinput` (`045e:028e`), compatible with SDL2, SDL3, Steam, and Proton.

## Features

- **Full Interactive Xbox 360 Layout:** Left Stick, Right Stick, A/B/X/Y, LB/RB, analog LT/RT triggers (`0–255`), 8-way D-Pad (with diagonal combinations), Back, Start, Guide, and LS/RS click buttons.
- **Right Stick Auto-LB Mode (`Hold LB While Dragging`):** Enabled by default and persisted across restarts. Dragging the Right Stick automatically presses `LB` (`BTN_TL`) on drag start, holds it continuously throughout movement, and releases `LB` while centering the stick on mouse release.
- **Multi-Interaction Support:** Left-click for momentary press/drag; right-click on any button, trigger, or D-Pad direction to toggle hold-lock while using the left mouse button elsewhere.
- **Safe Focus Handling:** Automatically releases all pressed buttons and centers sticks when the window loses focus or closes.

## Build

### Requirements

- Qt5 (`qt5-base`)
- CMake 3.16 or newer
- Linux kernel `uinput` module

### Compile

```bash
cmake -S . -B build
cmake --build build -j$(nproc)
