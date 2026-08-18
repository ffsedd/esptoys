````text
# ESPtoys

Small ESP32-based hardware projects and experiments.

This repository contains simple, focused firmware projects built around ESP32
development boards and inexpensive electronic components.

## Projects

### PomToy

A physical Pomodoro timer based on ESP32-C3.

Features:

- Work / break timer
- Physical button control
- Red LED for work phase
- Green LED for break phase
- Buzzer with different sounds
- MAX7219 8x8 LED matrix
- Completed Pomodoro counter
- Work-progress bar
- Serial status output

Firmware:

```text
firmware/pomtoy/
````

See [`firmware/pomtoy/README.md`](firmware/pomtoy/README.md) for details.

## Repository Structure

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

The projects are intentionally kept small and modular.

Each firmware project contains its own:

* Hardware configuration
* Application logic
* Build system
* Peripheral drivers
* Project documentation

The firmware does not depend on a large framework beyond the Arduino ESP32
core unless explicitly stated by the individual project.

## Building

Enter the project directory and use its Makefile.

For example:

```bash
cd firmware/pomtoy
make
```

To upload:

```bash
make upload
```

## Hardware

The projects are designed primarily for inexpensive ESP32 development boards
and readily available modules.

Typical components include:

* ESP32-C3
* LEDs
* Buttons
* Buzzers
* Sensors
* MAX7219 LED matrices
* Small displays
* Serial peripherals

## License

Choose a license before publishing the repository.

```
```
