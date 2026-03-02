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

- `driver_microstep`  
  Must match THB7128 DIP microstep setting.

- `pressure_beat_bpm`  
  Target pulse cycle frequency (beats per minute).

- `pressure_systole_percent`  
  Fraction of each beat spent in forward stroke.

- `pressure_stroke_um`  
  Requested one-way linear stroke in micrometers.

- `screw_lead_um_per_rev`  
  Mechanical lead model for screw translation.

- `motor_to_screw_rev_num` and `motor_to_screw_rev_den`  
  Belt/pulley ratio model (motor revs per screw rev).

- `step_rate_systole_max_sps` and `step_rate_diastole_max_sps`  
  Step-rate limits to avoid stall and resonance.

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
2. Match `driver_microstep` to DIP setting.
3. Start with lower BPM and moderate stroke.
4. Increase `pressure_stroke_um` gradually while monitoring smoothness and temperature.
5. If motor sings/stalls, reduce BPM or stroke, or lower microstep complexity.

## Safety

This repository is for bench prototyping and research use.

It is not a certified medical device controller and is not intended for clinical use.
