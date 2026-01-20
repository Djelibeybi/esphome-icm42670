# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ESPHome external component for TDK InvenSense ICM-42670-P and ICM-42607-P 6-axis IMU sensors. Provides accelerometer, gyroscope, temperature, pitch/roll angles, motion detection, and orientation detection.

## Build and Test Commands

This is an ESPHome external component - there's no standalone build. To test changes:

```bash
# Validate configuration syntax
esphome config example.yaml

# Compile without uploading
esphome compile example.yaml

# Compile and upload to device
esphome run example.yaml
```

## Architecture

### Component Structure

The component follows ESPHome's external component pattern with a Python configuration layer that generates C++ code:

```
components/icm42670/
├── __init__.py          # Core config schema, enums, to_code() generator
├── sensor.py            # Sensor platform (accel, gyro, temp, pitch, roll)
├── binary_sensor.py     # Binary sensor platform (motion, wake-on-motion)
├── text_sensor.py       # Text sensor platform (orientation)
├── icm42670.h           # C++ header: register map, enums, class definitions
└── icm42670.cpp         # C++ implementation: I2C communication, data processing
```

### Python → C++ Code Generation Flow

1. User YAML validated against `CONFIG_SCHEMA` in `__init__.py`
2. `to_code()` generates C++ variable declarations and method calls
3. Platform files (`sensor.py`, etc.) register child sensors with parent component
4. ESPHome compiles generated C++ with component implementation

### Key C++ Classes

- **ICM42670Component**: Main component extending `PollingComponent` + `I2CDevice`. Handles device initialization, periodic sensor reads, and automation trigger detection.
- **ICM42670MotionBinarySensor**: Software motion detection comparing acceleration magnitude to gravity (9.80665 m/s²)
- **ICM42670WoMBinarySensor**: Hardware Wake-on-Motion using GPIO interrupt
- **ICM42670OrientationTextSensor**: Determines device orientation from gravity vector

### Data Flow

1. `update()` burst-reads 14 bytes (temp + 3-axis accel + 3-axis gyro)
2. Raw big-endian values converted using LSB sensitivity factors
3. Pitch/roll calculated via `atan2()` from acceleration vector
4. `loop()` checks motion/orientation triggers every cycle (separate from polling interval)

### Register Access

The ICM-42670-P has two register banks:
- **Direct registers** (0x00-0x7E): Standard I2C read/write
- **MREG1 registers** (indirect): Access via `read_mreg1_register()`/`write_mreg1_register()` using block select + address + data registers

### Shared Enums

Enum definitions in `__init__.py` (Python) must match `icm42670.h` (C++):
- `AccelScale`: 2G, 4G, 8G, 16G
- `GyroScale`: 250DPS, 500DPS, 1000DPS, 2000DPS
- `AccelODR`/`GyroODR`: Output data rates
- `AccelPowerMode`/`GyroPowerMode`: Power modes

### Device Variants

| Device | WHO_AM_I | Differences |
|--------|----------|-------------|
| ICM-42607-P | 0x60 | Lower power |
| ICM-42670-P | 0x67 | Standard |

Component auto-detects variant via WHO_AM_I register and logs it.

## ESP32-S3-BOX-3 Notes

The primary target device. Key differences from generic wiring:
- I2C: GPIO8 (SDA), GPIO18 (SCL) - not GPIO9
- I2C address fixed at 0x68 (AD0 tied to GND)
- INT1/INT2 not connected - hardware WoM unavailable, use software motion detection
