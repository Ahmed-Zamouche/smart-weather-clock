# SmartClock firmware — 1.0.0

Clock-only firmware for the SD Pro smart clock (ESP-12F / ESP8266, 4 MB flash, ST7789 240×240 LCD). The display shows the local time and date. The device uses NTP for time synchronization and includes Wi-Fi setup, a password-protected settings page, browser-based firmware upload, and ArduinoOTA. There is no Claude monitoring or relay integration.

## Build

```sh
python3 -m pip install platformio
pio run -e smartclock
```

The output image is `.pio/build/smartclock/firmware.bin`. The first build downloads the ESP8266 toolchain and ArduinoJson. The LCD pin and panel defaults are configured in `[lcd] build_flags` in `platformio.ini`.

For host-side settings and web-page tests, build once to install the PlatformIO dependencies, then run:

```sh
test/pc/run.sh
test/pc/web/run.sh /tmp/smartclock-web
```

Both OTA methods are retained:

- ArduinoOTA, protected by the administrator password shown during setup. To use the PlatformIO environment, set `SMARTCLOCK_OTA_PASS` and change `upload_port` in `platformio.ini` to the device’s `smartclock-XXXX.local` hostname.
- Authenticated firmware upload at `http://<clock-ip>/update`. Settings are preserved when firmware is updated.

## First serial flash

The ESP8266 uses 3.3 V logic. **Never connect a 5 V serial signal to RX.** Use a 3.3 V USB-to-serial adapter and connect adapter TX to board RX, adapter RX to board TX, and grounds together. Pull GPIO0 to GND while powering on to enter the bootloader; keep it grounded during flashing.

The original stock firmware was not backed up by this project. A full-chip erase permanently removes it and the device’s saved Wi-Fi and manufacturer activation state. Do not erase unless you accept that the stock firmware may not be recoverable.

To flash the built firmware over serial, install esptool and erase/write/verify the ESP8266 at address `0x0`. For the project’s guided procedure, use `tools/clean_flash.sh <port> .pio/build/smartclock/firmware.bin`; this script performs a full erase, so review the warning above before running it.

After the first boot without saved Wi-Fi credentials, connect to the `SmartClock-XXXX` access point using the password shown on screen. Open `http://192.168.4.1`, choose a 2.4 GHz Wi-Fi network, and save. On the connected network, visit the clock’s IP address to configure its time zone, language, brightness, and administrator password.

## PlatformIO configuration

- Platform: `espressif8266@4.2.1`, Arduino framework, `esp12e` board
- Flash: 4 MB, DOUT mode, `eagle.flash.4m1m.ld` layout with OTA staging and LittleFS
- CPU: 160 MHz
- Dependency: ArduinoJson 7.4.2
