# PlatformIO Project

```bash
$ pio --version
PlatformIO Core, version 6.1.19
```

## Hardware

* ESP32-S3-WROOM-1U-N16-R8

### Schematics

```text
3V3 -- [ LDR ] -- pin2 -- [ 10k Ohm ] -- GND
```

* `pin2` reads the light level (published as lux over MQTT)
* RGB LED receives color updates over MQTT

## Initial WiFi Setup

WiFi credentials are not hardcoded; they're configured over the serial console using the [ESP32 Wifi CLI](https://github.com/hpsaturn/esp32-wifi-cli) ([PlatformIO registry](https://registry.platformio.org/libraries/hpsaturn/ESP32%20Wifi%20CLI)) library, which persists them in flash

1. Flash the firmware and open the serial monitor
   ```
   pio device monitor -b 115200 --raw
   ```
2. At the `wcli` prompt, connect to your network:
   ```
   nmcli connect <SSID> password <PASSWORD>
   ```
   `connect` and `password` are literal keywords, not placeholders. `<SSID>` can contain spaces without quotes, but `<PASSWORD>` must be wrapped in double quotes (`"..."`) if it contains spaces
3. The device stores the credentials in flash
4. Make sure auto-connect on boot is enabled so the device reconnects on subsequent boots without manual intervention:
   ```
   nmcli auto enable
   ```

Useful `nmcli` commands:

* `nmcli status` — WiFi status information
* `nmcli scan` — scan for nearby WiFi networks
* `nmcli list` — list saved networks
* `nmcli select #` — set the default network by ID
* `nmcli mode multi` / `nmcli mode single` — auto-detect among saved networks vs. force a single default

## MQTT

| Topic          | Direction | Example payload |
|----------------|-----------|------------------|
| `<prefix>/led` | subscribe | `255 0 0`        |
| `<prefix>/lux` | publish   | `{"lx":512}`     |

## Commands

* **Build:** `pio run`
* **Clean:** `pio run -t clean`
* **Upload:** `pio run -t upload`
* **Monitor:** `pio device monitor -b 115200 --raw`
* **Upload & Monitor:** `pio run -t upload -t monitor`
