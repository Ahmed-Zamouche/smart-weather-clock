# SmartClock — ESP8266 clock firmware

Clock-only firmware for the SD Pro smart clock (ESP-12F / ESP8266, 4 MB flash, ST7789 240×240 LCD). It displays the time and date, synchronizes time over NTP, and retains Wi-Fi setup, a password-protected settings page, and over-the-air firmware updates. It does not connect to Claude, a relay server, or any usage-monitoring service.

## Build

```sh
cd hardware
python3 -m pip install platformio
pio run -e smartclock
```

The firmware image is `hardware/.pio/build/smartclock/firmware.bin`. PlatformIO downloads the ESP8266 toolchain and ArduinoJson on the first build.

## First flash and setup

The first installation requires a 3.3 V USB-to-serial adapter and the ESP8266 boot-mode wiring described in [`hardware/README.md`](hardware/README.md). **Do not connect a 5 V serial signal to the ESP8266.** Erasing flash removes the stock firmware and saved device state; this project does not include or restore the manufacturer firmware.

After flashing and booting, the clock opens a Wi-Fi setup network. Connect to the network name and password shown on the display, then use its setup page to select your 2.4 GHz Wi-Fi network. The clock joins the network and starts NTP time synchronization.

## Settings and OTA

Open the clock’s IP address in a browser to change its time zone, display language, brightness, and administrator password. The administrator password also protects ArduinoOTA. The settings page provides a second OTA method: upload a firmware `.bin` from the **Firmware update** page. OTA updates preserve saved settings.

The PlatformIO `smartclock-ota` environment uses `SMARTCLOCK_OTA_PASS` for the OTA password and requires setting `upload_port` to the clock’s `smartclock-XXXX.local` hostname before use.

## Hardware and tests

See [`hardware/README.md`](hardware/README.md) for board details, flashing guidance, and build commands. Run the host-side checks with `hardware/test/pc/run.sh` after building once.
