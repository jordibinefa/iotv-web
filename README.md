# IoT-Vertebrae Web

> 📖 [Llegeix-me en català](LLEGEIX-ME.md)

Web platform for the [IoT-Vertebrae](https://github.com/jordibinefa/IoT-Vertebrae) modular industrial IoT system. Served at **[iotv.binefa.cat](https://iotv.binefa.cat)**.

## What's here

| Path | Description | URL |
|------|-------------|-----|
| `www/index.html` | Main navigation index | `iotv.binefa.cat/` |
| `www/ideLib/` | Arduino library — installation, examples, API reference | `iotv.binefa.cat/ideLib/` |
| `www/webPrg/` | Web-based ESP32/ESP32-S3 firmware flasher (WebSerial) | `iotv.binefa.cat/webPrg/` |
| `www/apiPython/` | Python API reference (CAN v2.1, I2C, online simulator) | `iotv.binefa.cat/apiPython/` |
| `www/arduino/` | Arduino board package index files (`package_*.json`) | `iotv.binefa.cat/arduino/` |

All pages are trilingual (Catalan / Spanish / English), light mode by default with dark mode toggle, and share language and theme preferences via `localStorage`.

## What's NOT here

Large binary files are served from the VPS but excluded from the repo (see `.gitignore`):

- `www/arduino/**/*.zip` — Arduino board packages (~18–75 MB each)
- `www/webPrg/firmware/*.bin` / `*.merged.bin` — compiled firmware binaries

Board package URLs (for Arduino IDE → *Additional boards manager URLs*):

```
# IoT-Vertebrae (ESP32-S3, head02)
https://iotv.binefa.cat/arduino/iot-vertebrae/package_iotv_index.json

# IoT-Vertebrae Legacy (ESP32, head01)
https://iotv.binefa.cat/arduino/iot-vertebrae-legacy/package_iotv_legacy_index.json

# IoT-Vertebrae QEMU Simulator
https://iotvsim.binefa.cat/arduino/package_iotv_qemu_index.json
```

## Related repositories

| Repo | Description |
|------|-------------|
| [jordibinefa/IoT-Vertebrae](https://github.com/jordibinefa/IoT-Vertebrae) | Hardware documentation: schematics, Node-RED flows, firmware, Python API |
| [jordibinefa/iotv](https://github.com/jordibinefa/iotv) | Python simulator (GitHub Pages) |

## Deploy

The site runs in Docker + Traefik on an OVH VPS (Debian). To update:

```bash
cd ~/iotv-web
git pull
# Static files are served directly — no build step needed.
```

## License

Content: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) · Code: MIT · Author: Jordi Binefa
