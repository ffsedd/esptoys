#line 1 "/home/m/dev/esptoys/firmware/pomtoy/README.md"
# PomToy

A simple hardware Pomodoro timer based on ESP32-C3.

## Features

- Work / break timer
- Physical button control
- Red LED for work
- Green LED for break
- Buzzer sounds
- MAX7219 8x8 LED matrix
- Completed Pomodoro counter
- Work-progress bar
- Serial status output

## Hardware

- ESP32-C3 SuperMini
- MAX7219 8x8 LED matrix
- Push button
- Red LED
- Green LED
- Buzzer

## Firmware

The firmware is located in `firmware/pomtoy/`.

## Build

```bash
cd firmware/pomtoy
make
````

## Upload

```bash
cd firmware/pomtoy
make upload
```

## Controls

| Action                    | Result          |
| ------------------------- | --------------- |
| Press button in IDLE      | Start Pomodoro  |
| Press button during WORK  | Cancel Pomodoro |
| Press button during BREAK | Cancel break    |
| Work timer finishes       | Start break     |
| Break timer finishes      | Return to IDLE  |

## Display

The MAX7219 8x8 LED matrix displays:

* Completed Pomodoros
* Work progress bar

The upper 7 rows show completed Pomodoros.

One additional dot is lit after each completed work period.

The bottom row shows work progress.

The progress bar starts full and turns LEDs off from left to right as the work period progresses.

## LEDs

* Red LED — work phase
* Green LED — break phase
* Both off — idle

## Sound

The buzzer provides:

* Welcome sound
* Start sound
* Periodic work tick
* Pomodoro completion sound
* Cancellation sound

## Configuration

Hardware pins and timer parameters are defined in:

`firmware/pomtoy/build_config.h`

For example:

```cpp
constexpr uint32_t WORK_DURATION_MS = 15UL * 60UL * 1000UL;
constexpr uint32_t BREAK_DURATION_MS = 5UL * 60UL * 1000UL;
```

## Project Structure

```text
.
├── firmware
│   └── pomtoy
│       ├── build_config.h
│       ├── button.cpp
│       ├── button.h
│       ├── Makefile
│       ├── matrix.cpp
│       ├── matrix.h
│       ├── pomodoro.cpp
│       ├── pomodoro.h
│       ├── pomtoy.ino
│       ├── sound.cpp
│       ├── sound.h
│       ├── status.cpp
│       ├── status.h
│       ├── ticker.cpp
│       └── ticker.h
└── README.md
```

## Development

The firmware is split into small modules:

* `pomodoro.*` — timer state machine
* `button.*` — button debouncing and events
* `ticker.*` — periodic work-phase ticks
* `sound.*` — buzzer sounds
* `matrix.*` — MAX7219 display
* `status.*` — serial diagnostics
* `build_config.h` — hardware and timing configuration
* `pomtoy.ino` — application orchestration

## License
