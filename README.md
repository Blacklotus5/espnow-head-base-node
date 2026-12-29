# ESP-NOW Head and Base Node

This repository holds Arduino and STM32 sketches for sending orientation angles wirelessly over ESP-NOW between two ESP32 boards and passing them over UART to an STM32 board (such as a Nucleo-G491RE) to drive servos.

## Contents

- `transmitter.ino` - Reads pitch from an MPU6050 over I2C, connects briefly to Wi-Fi to lock the router channel, and sends a `float pitch` payload over ESP-NOW to the receiver MAC address.
- `reciever.ino` - Receives the ESP-NOW packet using the ESP32 Core 3.x callback signature (`esp_now_recv_info_t`), copies the payload and sets a `volatile bool` flag inside the callback, and forwards the angle over `Serial2` (`RX=16`, `TX=17`) at `115200` baud from the main loop.
- `ESP32_comm.ino` - Helper sketch handling quaternion state and yaw smoothing, communicating over `Serial2` (`RX=16`, `TX=17`) at `115200` baud.
- `stm32.ino` - Nucleo-G491RE sketch that listens on `HardwareSerial Serial1(PA10, PA9)` at `115200` baud and drives a single servo on `PA0`.
- `stm32_comm.ino` - Alternate STM32 serial-to-servo test sketch using `SerialDebug(PA3, PA2)` and a servo on `PA8`.
- `Turret_Follower/head_node.ino` - Sends both `pitch` and `yaw` using MPU6050 and QMC5883L compass data over ESP-NOW.
- `Turret_Follower/base_node.ino` - Receives the `pitch` and `yaw` struct over ESP-NOW on the base ESP32.
- `Turret_Follower/nucleo.ino` - Reads smoothed pan/tilt angles on `HardwareSerial ReceiverSerial(PA10, PA9)` and drives two servos on `PA0` (pan) and `PA1` (tilt).
- `Turret_Follower/hal_stm32.cpp` - Currently an empty placeholder file (0 bytes).

## Hardware

- Two ESP32 development boards
- MPU6050 6-DoF IMU (and QMC5883L compass for `Turret_Follower/head_node.ino`)
- STM32 Nucleo-G491RE and one or two hobby servos for the follower sketches

## Pin Connections

### Transmitter ESP32 to MPU6050 (I2C)
- `SDA` to GPIO `21`
- `SCL` to GPIO `22`
- `VCC` to `3.3V`, `GND` to `GND`

### Receiver ESP32 to STM32 (UART, 115200 baud)
- ESP32 `TX2` (GPIO `17`) to STM32 `RX` (`PA10` / `D2`)
- ESP32 `RX2` (GPIO `16`) to STM32 `TX` (`PA9` / `D8`)
- Connect grounds together

### STM32 Servo Pins
- `stm32.ino`: `PA0`
- `stm32_comm.ino`: `PA8`
- `Turret_Follower/nucleo.ino`: pan on `PA0` (`A0`), tilt on `PA1` (`A1`)

## Setup Notes

1. Before uploading, update the Wi-Fi SSID, password, and receiver MAC address at the top of the transmitter and receiver sketches to match your own network and hardware.
2. Flash the transmitter and receiver ESP32 sketches first and confirm UART output at `115200` baud.
3. Keeping Serial prints out of the ESP-NOW receive callback avoids stability issues on the ESP32; `reciever.ino` sets a flag and handles UART forwarding inside `loop()`.
4. Required libraries include `Adafruit_MPU6050`, `Adafruit_Sensor`, `QMC5883LCompass` (for `head_node.ino`), and `Servo` (for the STM32 sketches).
