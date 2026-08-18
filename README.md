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

* `pin2` reads the light level (published as lux over MQTT).
* RGB LED receives color updates over MQTT.

## MQTT

| Topic          | Direction | Example payload |
|----------------|-----------|------------------|
| `<prefix>/led` | subscribe | `255 0 0`        |
| `<prefix>/lux` | publish   | `{"lx":512}`     |

## Commands

* **Build:** `pio run`
* **Clean:** `pio run -t clean`
* **Upload:** `pio run -t upload`
* **Monitor:** `pio device monitor`
* **Upload & Monitor:** `pio run -t upload --t monitor`
