# Desk Weather Clock (GeekMagic-S3) — Freenove ESP32-S3 4.0" port

ESP32-S3 firmware for displaying current time, date, weather, and image notifications from other devices on a **Freenove ESP32-S3 Display 4.0" (FNK0104S) — 320×480 ST7796 IPS touchscreen**.

This fork ports [Timschneeb/esp32-weather-clock-cube](https://github.com/Timschneeb/esp32-weather-clock-cube) from the 240×240 GeekMagic-S3 cube to the Freenove 4.0" board:

- **Display**: ST7796, 320×480 portrait, SPI @ 80 MHz, inversion on
  - MOSI 11, SCLK 12, CS 10, DC 46, RST -1, backlight GPIO 45 (active HIGH PWM)
- **Touch**: FT6336U capacitive touch over I2C (SDA 16, SCL 15, RST 18, INT 17); tap toggles display sleep
- **MCU/flash**: ESP32-S3-WROOM-1-N16R8 (16 MB flash, 8 MB OPI PSRAM)
- **UI**: rebuilt clock/weather dashboard for 320×480 with a 60 px clock, 48 px temperature/humidity and 28 px min/max labels; WiFi setup screen with QR code and per-boot random AP password; live seconds counter, weather condition/wind/pressure/feels-like stats, swipeable album pages with page dots
- **Content pages**: 320×480 calendar, Amazon deliveries/Vine, and SPCA bunny pages rendered by `geekmagic-calendar`, uploaded to `/album` and rotated automatically (swipe left/right to browse)
- **Firmware**: full upstream feature set (OpenWeatherMap clock/weather, web UI at `http://<ip>/`, image/message/keepalive HTTP API, OTA update)

The original GeekMagic-S3 240×240 pinout is available in the `upstream` Git remote if needed.

<img src="meta/demo.jpg" width="150" />

## Features

- Support for the built-in capacitive touch button on top of the chassis to toggle power
- Can display remote images by calling the `/show_image?url=<image_url>` endpoint or by POSTing images directly to `/show_image`
- Can show text messages as an overlay by calling the `/show_message?msg=<text>&duration=<time_in_ms>` endpoint
- Synchronizes its power state with your computer (remote device must call `/keepalive` endpoint at least every <5 minutes to stay on)
- Clock and weather display using OpenWeatherMap API, including temperature, humidity, min/max temperature
- Web configuration UI: WiFi, weather API key, display settings, etc.
- Falls back to AP mode if WiFi is not configured or unavailable: the display shows a WiFi join QR code and the `ESP32_AP` password, which is randomly generated on every boot
- Captive portal: joining the setup AP automatically opens the configuration page on phones and laptops (DNS wildcard + HTTP redirect)
- Touch gestures: swipe left/right to move between the clock and uploaded content pages with slide transitions; page dots show the current position; auto-rotates every `Image / page rotation (seconds)` interval when content is present
- Night brightness: configurable start/end hours and dim brightness in the web UI; transitions fade smoothly
- Microphone sound boost: on-board ES8311/MEMS microphone monitors ambient sound and fades brightness up to the configured sound brightness, then fades back down after ~4 s of quiet
- Diagnostics: `GET /diag` reports heap, microphone RMS/peak and current backlight PWM value
- Album HTTP API: `POST /album/upload` (multipart field `file`), `GET /album/list`, `GET /album/get?name=...`, `GET /album/delete?name=...`

## Build

This project is designed to be built using [PlatformIO](https://platformio.org/):

```
pio run -t uploadfs     # Upload SPIFFS flash image (web UI, weather icons)
pio run -t upload       # Upload firmware
```

For Freenove FNK0104S via USB-C/esptool, the merged image is produced at
`.pio/build/esp32-s3-devkitm-1/firmware_merged.bin`:

```
pio run
pio run -t uploadfs
esptool.py --chip esp32s3 --port /dev/ttyACM0 write_flash 0x0 .pio/build/esp32-s3-devkitm-1/firmware_merged.bin
```

(On Linux make sure your user is in the `dialout` group or has access to
`/dev/ttyACM0`.) The merged image pads to the full 16 MB flash (mostly `0xFF`),
so flashing it erases the NVS partition and all saved settings. Use it for
first-time provisioning or recovery only.

### Updating firmware without re-provisioning

WiFi credentials, weather settings, timezone and brightness are stored in NVS
at `0x9000`. To keep them across a USB firmware update, flash only the app
(and `spiffs.bin` at `0x910000` when the web UI or icons changed):

```
# firmware only (preserves NVS + SPIFFS)
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 460800 \
  write_flash 0x10000 .pio/build/esp32-s3-devkitm-1/firmware.bin

# firmware + web UI/assets (still preserves NVS at 0x9000)
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 460800 \
  write_flash 0x10000 .pio/build/esp32-s3-devkitm-1/firmware.bin \
              0x910000 .pio/build/esp32-s3-devkitm-1/spiffs.bin
```

Web OTA updates via `http://<ip>/update` also update only the app and preserve
NVS. The API key is never echoed back into the web page; leave its field blank
to keep the existing key. The WiFi password is populated in the password field
(masked until "Show WiFi password" is checked), so saving the page never writes
a masked placeholder.

After the initial flash (or recovery), the board starts the `ESP32_AP` setup hotspot.
Its 12-character password is randomized on each boot and shown on the display
together with a scannable WiFi join QR code. Join the network (or scan the QR
code); phones and laptops should automatically open the setup page via the
captive portal, otherwise browse to `http://192.168.4.1`. Set your WiFi
credentials (2.4 GHz), city, OpenWeatherMap API key and timezone, then reboot.
While connecting to a saved network the display shows its name; if the
connection fails it falls back to the setup screen with a fresh AP password.

### UI development

When adding or changing XML markup files in `lib/gui`, you must re-generate the C sources in that folder using [LVGL-Editor](https://lvgl.io/editor) or their CLI.
Do not edit the generated files directly (file name ending in `_gen`).

### Wokwi Simulator support

This project can be run in the [Wokwi simulator](https://wokwi.com/). Note that the simulator is much slower than the real hardware, so the display updates will be slow.

To run in Wokwi, build the project using PlatformIO. The build process (specifically `merge_bin.py`) will generate a merged binary image in `.pio/build/esp32-s3-devkitm-1/firmware_merged.bin`.

You can then either manually upload this binary to Wokwi together with the `wokwi.toml` and `diagram.json` files, or use Wokwi VS Code or Jetbrains CLion extension to run the simulator directly from inside your IDE (recommended).

## Acknowledgements

- Hardware designed and assembled by [GeekMagic](https://github.com/GeekMagicClock/GeekMagic-S3).
- [GeekMagic-S3-Frigate-Event-Viewer](https://github.com/Marijn0/GeekMagic-S3-Frigate-Event-Viewer) by [Marijn0](https://github.com/Marijn0/) was used as a template and re-written using FreeRTOS, LVGL, and ESP-IDF APIs.
