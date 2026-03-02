# Blood Pressure Actuator Firmware (STM32F103 + THB7128)

This project drives a syringe-pump mechanism as a pulsatile pressure actuator using an STM32F103 board and a THB7128-3 stepper driver.

## Current Status

- Firmware target: pulsatile back-and-forth linear actuation
- Motion profile: systole/diastole cycle with configurable BPM and stroke
- Build system: CMake + Ninja
- Toolchain: STM32 HAL

## Hardware Assumptions

- Motor driver: THB7128-3 (STEP/DIR/ENA interface)
- Wiring mode: common-anode style inputs to the driver (MCU drives the minus side)
- Driver microstep DIP must match firmware setting in `Core/Src/main.c`
- Screw lead currently modeled as about 1 mm per screw revolution

## Main Tuning Knobs

Edit these constants in `Core/Src/main.c`:

- `user_microstep`  
  Must match THB7128 DIP microstep setting.

- `user_pressure_beat_bpm`  
  Target pulse cycle frequency (beats per minute).

- `user_pressure_systole_percent`  
  Fraction of each beat spent in forward stroke.

- `user_pressure_stroke_um`  
  Requested one-way linear stroke in micrometers.

All other parameters are fixed/safe internal values unless you intentionally modify controller internals.

## Known Good Starting Presets

Use these as practical first tests, then tune from there.

| Profile | `user_microstep` | `user_pressure_beat_bpm` | `user_pressure_systole_percent` | `user_pressure_stroke_um` |
|---|---:|---:|---:|---:|
| Quiet | 4 | 45 | 50 | 1800 |
| Balanced | 2 | 60 | 50 | 2500 |
| High-Travel | 2 | 40 | 50 | 4000 |

Notes:

- Set driver DIP microstep to match `user_microstep` exactly.
- If motor sings or stalls, first reduce BPM, then reduce stroke.
- If motion is too small, increase stroke in 200 to 500 um steps.

## Motion Control Notes

The firmware includes:

- Direction setup delay before step pulses
- Ramped pulse timing in each stroke (accel/decel) to reduce motor singing
- Automatic stroke limiting at high BPM to keep within step-rate limits

At high BPM, requested stroke may be reduced automatically if mechanics cannot physically complete it in time.

## Build

From project root:

```bash
cmake --preset Debug
cmake --build --preset Debug
```

Expected output binary:

- `build/Debug/VSC_Blinky1.elf`

## Flash and Debug

Use VS Code ST-Link debug configuration to flash/run on target MCU.

Do not execute the `.elf` directly on macOS/Linux host shell; it is an ARM Cortex-M target binary.

## Recommended Tuning Procedure

1. Set a conservative current limit on THB7128 (motor-safe).
2. Match `user_microstep` to DIP setting.
3. Start with lower BPM and moderate stroke.
4. Increase `user_pressure_stroke_um` gradually while monitoring smoothness and temperature.
5. If motor sings/stalls, reduce BPM or stroke, or lower microstep complexity.

## Safety

This repository is for bench prototyping and research use.

It is not a certified medical device controller and is not intended for clinical use.
