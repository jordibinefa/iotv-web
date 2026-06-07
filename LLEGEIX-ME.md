# IoT-Vertebrae Web

Plataforma web del sistema IoT modular [IoT-Vertebrae](https://github.com/jordibinefa/IoT-Vertebrae). Servida a **[iotv.binefa.cat](https://iotv.binefa.cat)**.

## Contingut

| Ruta | Descripció | URL |
|------|------------|-----|
| `www/index.html` | Índex de navegació central | `iotv.binefa.cat/` |
| `www/ideLib/` | Biblioteca Arduino — instal·lació, exemples, referència API | `iotv.binefa.cat/ideLib/` |
| `www/webPrg/` | Programador de firmware ESP32/ESP32-S3 via WebSerial | `iotv.binefa.cat/webPrg/` |
| `www/apiPython/` | Referència API Python (CAN v2.1, I2C, simulador en línia) | `iotv.binefa.cat/apiPython/` |
| `www/arduino/` | Fitxers d'índex dels board packages (`package_*.json`) | `iotv.binefa.cat/arduino/` |

Totes les pàgines són trilingües (català / castellà / anglès), mode clar per defecte amb toggle de mode fosc, i comparteixen les preferències d'idioma i tema via `localStorage`.

## Què NO hi és

Els fitxers binaris pesats es serveixen des del VPS però estan exclosos del repo (vegeu `.gitignore`):

- `www/arduino/**/*.zip` — board packages d'Arduino (~18–75 MB cadascun)
- `www/webPrg/firmware/*.bin` / `*.merged.bin` — binaris de firmware compilats

URL dels board packages (per a l'IDE d'Arduino → *URL addicionals del gestor de plaques*):

```
# IoT-Vertebrae (ESP32-S3, head02)
https://iotv.binefa.cat/arduino/iot-vertebrae/package_iotv_index.json

# IoT-Vertebrae Legacy (ESP32, head01)
https://iotv.binefa.cat/arduino/iot-vertebrae-legacy/package_iotv_legacy_index.json

# IoT-Vertebrae QEMU Simulador
https://iotvsim.binefa.cat/arduino/package_iotv_qemu_index.json
```

## Repositoris relacionats

| Repo | Descripció |
|------|------------|
| [jordibinefa/IoT-Vertebrae](https://github.com/jordibinefa/IoT-Vertebrae) | Documentació de maquinari: esquemes, Node-RED, firmware, API Python |
| [jordibinefa/iotv](https://github.com/jordibinefa/iotv) | Simulador Python (GitHub Pages) |

## Desplegament

El lloc funciona amb Docker + Traefik en un VPS OVH (Debian). Per actualitzar:

```bash
cd ~/iotv-web
git pull
# Els fitxers estàtics es serveixen directament — no cal cap pas de compilació.
```

## Llicència

Contingut: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) · Codi: MIT · Autor: Jordi Binefa
