# MicroPipBoy Firmware

MicroPipBoy is an ESP32-powered take on the classic Pip-Boy that renders a multi-screen UI on a TFT_eSPI-compatible display.  The firmware drives clock, status, and inventory panels while animating a Vault Boy sprite and synchronizing time over Wi-Fi.

## Features
- **Multi-screen navigation:** Cycle between clock, status, and inventory layouts with the joystick.
- **Responsive input loop:** Non-blocking timing keeps joystick reads, animations, and screen redraws fluid.
- **Inventory metadata:** Item actions and stat adjustments are defined in a single `InventoryItem` table.
- **RTC + NTP synchronization:** Uses an attached DS1307 and Wi-Fi for timekeeping, with on-screen warnings when sync fails.
- **Reusable graphics sprite:** Allocates the Vault Boy sprite once and reuses it for smoother animation.

## Hardware & Libraries
- ESP32 development board
- TFT display supported by [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI)
- DS1307 RTC module connected over I2C
- 2-axis joystick with push button
- Arduino Core for ESP32 and the `RTClib`, `WiFi`, and `time` libraries

Configure display pins and rotation in the `User_Setup.h` that ships with TFT_eSPI so they match your wiring.

## Configuration
1. Copy `wifi_config.h` if necessary and set `WIFI_SSID` / `WIFI_PASSWORD` to your network credentials.
2. Adjust the joystick deadzone by calling `setJoystickDeadzone(x, y)` during setup if your hardware requires tuning.
3. Customize inventory items by editing the `inventoryItems` array in `pipboy.ino`.
4. Update `gmtOffset_sec` and `daylightOffset_sec` to reflect your time zone.

## Building & Uploading
1. Install the ESP32 board package in the Arduino IDE (`Tools → Board → Boards Manager`).
2. Select your ESP32 board and appropriate COM port.
3. Ensure the required libraries are installed via the Library Manager (`TFT_eSPI`, `RTClib`).
4. Open `pipboy.ino` in the Arduino IDE, verify/compile, then upload to the board.

## Runtime Behavior
- **Clock screen:** Displays the time from the RTC (or `millis()` fallback) and surfaces a warning if synchronization fails.
- **Status screen:** Shows HP/RAD bars and animates the Vault Boy frames stored in PROGMEM.
- **Inventory screen:** Highlights the currently selected item and applies its effects when the joystick button is pressed.

During Wi-Fi connection or NTP failures, the firmware keeps the UI responsive and falls back to RTC or internal timing while flagging potential drift to the user.

## Troubleshooting
- If the display stays blank, confirm TFT_eSPI is configured for your wiring and that the SPI pins match your board.
- Check serial output at 115200 baud for Wi-Fi and RTC diagnostics.
- When time warnings persist, verify Wi-Fi credentials and that NTP traffic is permitted on your network.
