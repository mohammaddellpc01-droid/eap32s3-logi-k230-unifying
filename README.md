# ESP32-S3 Logitech K230 Unifying Controller

A wireless Logitech Unifying keyboard controller running on an **ESP32-S3** and **nRF24L01+**, controlled over Wi-Fi from a phone web interface at `http://192.168.4.1`.

## Hardware & Setup
- **Microcontroller:** ESP32-S3 (`115200` baud serial monitor)
- **Transceiver:** nRF24L01+ powered strictly from **3.3V** (never 5V) with a **220µF** decoupling capacitor across `3V3` and `GND`
- **SPI Wiring:** `CE=4`, `CSN=5`, `SCK=12`, `MISO=13`, `MOSI=11`
- **Wi-Fi Soft-AP:** `Logi-Remote` on channel `1` (`http://192.168.4.1`) with `WiFi.setSleep(false)`
- **Testing Tip:** Keep the physical Logitech K230 turned off during testing so it does not compete on the receiver link.

## How It Works & Key Fixes
- **Pairing & AES-128:** Performs Unifying pairing (`pair()`), derives the 16-byte `device_key`, and encrypts `0xD3` keyboard frames (`typee()`) with key-down and key-up packets.
- **EEPROM Persistence:** Saves the channel, RF address, and AES key to EEPROM and restores them on boot via `init_from_eeprom()` instead of running un-ACKed register hops.
- **Link & Typing Stability:** Retries on the active channel before hopping, increments the frame counter across packets, and passes modifier bytes (`plain_payload[0]`) for uppercase and shifted characters alongside `{TAG}` and media key support.

## Upstream Credit & License
- Adapted from [`bilogic/logitech-unifying-device`](https://github.com/bilogic/logitech-unifying-device).
- Keep the existing GPL licence headers in `ludevice.h` and `ludevice.cpp` intact when sharing or modifying the code.
