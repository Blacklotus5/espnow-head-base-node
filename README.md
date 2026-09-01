# ESP-NOW Wireless Sensor Bridge

This repository contains the firmware and communication architecture for a high-speed, low-latency wireless bridge utilizing the ESP-NOW protocol. The system captures physical orientation data from an IMU and transmits it wirelessly from one ESP32 to another, outputting the data as a serial stream.

## System Architecture

The architecture consists of two dedicated processing nodes:
1. **Transmitter Node (ESP32):** Captures pitch data from an MPU6050 accelerometer/gyroscope and broadcasts it via ESP-NOW.
2. **Receiver Node (ESP32):** Receives the ESP-NOW packets and relays the payload via a physical UART connection to any connected downstream device.

## Hardware Requirements
* 2x ESP32 Development Boards
* 1x MPU6050 6-DoF Sensor

## Software Modules

### 1. Transmitter Node
The transmitter acts as the sensor data acquisition and broadcast unit.
* **Sensor Integration:** Utilizes the `Adafruit_MPU6050` library to read hardware interrupts and motion data, calculating pitch directly from raw acceleration vectors.
* **Network Synchronization:** Connects to a local Wi-Fi network momentarily to synchronize its operating channel with the local router, preventing channel hopping packet loss.
* **ESP-NOW Broadcast:** Data is structured into a `struct_message` payload containing a single `float` and broadcast directly to the receiver's hardcoded MAC address.

### 2. Receiver Node
The receiver acts as a strict wireless-to-serial bridge.
* **Wi-Fi Mode:** Initializes on the Station (STA) Wi-Fi mode to ensure it remains locked onto the same communication channel as the transmitter.
* **Interrupt Handling:** An ESP-NOW callback function (`OnDataRecv`) triggers upon packet arrival, mapping the incoming bytes to a local data structure and setting a `volatile bool` flag.
* **Safe Serial Output:** To maintain RTOS stability and avoid hardware panics, all hardware Serial print operations are kept strictly outside the asynchronous Wi-Fi callback and executed sequentially in the main loop.
* **UART Forwarding:** The received payload is forwarded over hardware serial (TX=17, RX=16) at 115200 baud, terminated with a newline (`\n`), making it easy to parse by any connected microcontroller or PC.

## Pin Mappings

### Transmitter Node (I2C Sensor)
* MPU6050 SDA → ESP32 Pin 21 (Default SDA)
* MPU6050 SCL → ESP32 Pin 22 (Default SCL)
* 3.3V / GND → 3.3V / GND

### Receiver Node (UART Output)
* ESP32 TX2 (Pin 17) → Downstream Device RX
* ESP32 RX2 (Pin 16) → Downstream Device TX
* Common Ground → Downstream Device GND
