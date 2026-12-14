# Tiny Rabbit : Nano v3.1 — ESP32-CAM Safe Wiring & Flash Guide

## 1. Power Safety (Zero-Brownout Rule)
- Feed `5 V / 3 A` regulated power in a **star topology** to `5V` and `GND` on ESP32-CAM.
- Place a `470 µF` electrolytic + `100 nF` ceramic decoupling capacitor right across `5V` and `GND` at the ESP32-CAM header.
- **Zero-Back-Feed USB Cable:** If flashing while powered from the external `5 V` rail, use a spare USB cable with ONLY the red `+5V` wire cut (keep `GND`, `D+`, `D-` intact). Never let laptop USB `5 V` fight the external `5 V` rail.

## 2. MicroSD Preparation (64 GB Single FAT32)
1. Format the 64 GB card as a single **FAT32** partition with **32 KB clusters** (never exFAT).
2. Run `python3 tools/sd_setup.py <sd_mount_path>` to initialize the `CHAKRA-FS v3` folders, dual A/B superblocks, and `1800_point_registry.json`.
3. Firmware mounts in **1-bit `SD_MMC` mode** (`SD_MMC.begin("/sdcard", true)`), leaving `GPIO 4/12/13` free.

## 3. Flashing ESP32-CAM (AI-Thinker)
1. **Slide the microSD card out ~2 mm** before flashing (prevents `GPIO 2` / `GPIO 15` strapping interference).
2. Bridge `GPIO 0` to `GND` (flash mode).
3. Connect USB-TTL (`TX -> U0R`, `RX -> U0T`, `GND -> GND`; `3.3 V` logic level).
4. Flash with PlatformIO (`pio run -e esp32cam -t upload`) or Arduino IDE (`AI Thinker ESP32-CAM`, Partition Scheme: `Huge APP`).
5. Remove the `GPIO 0 -> GND` jumper, push the microSD card back in, and press `RST`.

## 4. First Boot Verification
1. Open Serial Monitor at `115200` baud — confirm `[CHAKRA-FS] Mounted OK` and `[WEB-UI] Connect to 'TinyRabbit-AP'`.
2. Join Wi-Fi **`TinyRabbit-AP`** (password: **`rabbit1800`**) on your phone.
3. Open **`http://192.168.4.1`** — browser RTC sync fires automatically via `/api/time`.

## 5. Forbidden / Deferred Hardware
- **Forbidden GPIOs:** `GPIO 6–11` (internal flash). Do not pull `GPIO 0, 2, 12, 15` during boot.
- **External SPI Memory Chip:** Leave **unwired** until the exact laser-etched part number confirms `3.3 V` vs `1.8 V` supply rating.
