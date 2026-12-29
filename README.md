# DCC NeoPixel Decoder (ESP32) – 12 Channels / 12 Effects

A DIY NMRA DCC accessory decoder for independent control of **12 addressable NeoPixel LED strips (WS2812B / SK6812)** on an **ESP32 (38-pin)**, built for model railway layouts (Nano X-S88, MultiMaus, JMRI).

It occupies 3 consecutive NMRA accessory address blocks (12 turnout addresses in total) and includes 12 realistic lighting effects with live CV Direct tuning.

## Documentation & Firmware Files
* **[User & Service Manual (English PDF)](./Manual_DCC_NeoPixel_ESP32_EN.pdf)** – Schematics, pinout, DCC addressing, CV table, and detailed effect descriptions.
* **[Uživatelský a servisní manuál (Česky PDF)](./Manual_DCC_NeoPixel_ESP32_CZ.pdf)**
* **Firmware:** [`DCC_NeoPixel_Dekoder_12CH.ino`](./DCC_NeoPixel_Dekoder_12CH.ino), [`efekty.h`](./efekty.h), [`efekty.cpp`](./efekty.cpp)

## Key Features
* **12 Independent NeoPixel Channels:** Supports 1–16 LEDs per strip (3–8 LEDs recommended) on 12 safe ESP32 GPIO outputs.
* **12 Realistic Layout Lighting Effects:** Offices (`NEON`), Station Hall (`HALA`), Workshop (`DILNA`), CO2 Welding (`SVAR`), Campfire/Forge (`OHEN`), Roadwork Beacon (`MAJAK`), Funfair (`LUNA`), House Windows (`OKNA`), Engine Shed (`DEPO`), Platform (`NASTUP`), Modern Warehouse (`SKLAD_N`), and Old Warehouse Lamps (`SKLAD_S`).
* **NMRA Block Addressing:** Occupies 3 consecutive blocks (`CV1` to `CV1+2`, 12 turnouts). Straight (Green) turns the strip ON, Turnout (Red) turns it OFF.
* **EEPROM State Backup:** Remembers ON/OFF states of all 12 strips across power cycles.
* **Live CV Direct Programming:** Configure global brightness (`CV3`), LED count, effect type, animation speed %, and idle interval % per channel (`CV35`–`CV82`).

## Pinout (ESP32 38-pin)

| Strip / Channel | ESP32 Pin | Default Turnout (`CV1=1`) | Default Effect |
| :--- | :--- | :--- | :--- |
| **DCC Input** | **GPIO 27** | — | 6N137 optocoupler (pin 6) + 1.5kΩ pull-up to 3.3V |
| **Strip 1** | **GPIO 16** | Turnout 1 | `1 – NEON` (Offices, 8 LEDs) |
| **Strip 2** | **GPIO 17** | Turnout 2 | `2 – HALA` (Station Hall, 4 LEDs) |
| **Strip 3** | **GPIO 25** | Turnout 3 | `3 – DILNA` (Workshop, 6 LEDs) |
| **Strip 4** | **GPIO 26** | Turnout 4 | `4 – SVAR` (CO2 Welding, 3 LEDs) |
| **Strip 5** | **GPIO 13** | Turnout 5 | `5 – OHEN` (Fire / Forge, 3 LEDs) |
| **Strip 6** | **GPIO 14** | Turnout 6 | `6 – MAJAK` (Roadwork / Beacon, 6 LEDs) |
| **Strip 7** | **GPIO 18** | Turnout 7 | `7 – LUNA` (Funfair, 6 LEDs) |
| **Strip 8** | **GPIO 19** | Turnout 8 | `8 – OKNA` (House Windows, 5 LEDs) |
| **Strip 9** | **GPIO 21** | Turnout 9 | `9 – DEPO` (Engine Shed, 4 LEDs) |
| **Strip 10** | **GPIO 22** | Turnout 10 | `10 – NASTUP` (Platform, 5 LEDs) |
| **Strip 11** | **GPIO 32** | Turnout 11 | `11 – SKLAD_N` (Warehouse New LEDs, 4 LEDs) |
| **Strip 12** | **GPIO 33** | Turnout 12 | `12 – SKLAD_S` (Warehouse Old Lamps, 4 LEDs) |

## Libraries Used
* `NmraDcc`
* `Adafruit_NeoPixel`
* `EEPROM` (ESP32 core)
