# Smart plant monitor

Waters a plant in short bursts when the soil is dry, and knows when to stop trying.

**[Try it in your browser](https://nodenexus.github.io/Smart-Plant-Monitoring-System-/)**

[![Smart plant monitor, shown in its browser demo](https://nodenexus.github.io/Smart-Plant-Monitoring-System-/preview.png)](https://nodenexus.github.io/Smart-Plant-Monitoring-System-/)

## What it does

- Waters for four seconds when the soil is under 30%, then waits three minutes for it to soak in.
- Gives up after five waterings that change nothing, because then the tank is probably empty.
- Pauses when the soil probe is unplugged.
- Waters without Wi-Fi too. The page adds readings and a button.

## Parts

- ESP32 dev board
- Capacitive soil moisture probe
- DHT11
- Small pump with a relay or MOSFET
- Water tank

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| DHT11 | DATA | GPIO4 |  |
| Soil probe | AOUT | GPIO34 | power it from 3.3 V |
| Pump driver | IN | GPIO25 |  |

Sensors to 3.3 V. Give the pump its own supply and join the grounds.

## Build it

1. Next to `SmartPlantMonitor.ino`, copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password in it. Git ignores that file.
2. Open `SmartPlantMonitor.ino` in the Arduino IDE, choose the board **ESP32 Dev Module** and upload.
3. Open the Serial Monitor at 115200 baud. It prints the address to open on your phone.
4. Calibrate: note the millivolts printed with the probe in dry air and in a glass of water, and set `SOIL_DRY_MV` and `SOIL_WET_MV`.

Libraries, from the Arduino Library Manager: ArduinoJson 7.4.3, DHT sensor library 1.4.7, Adafruit Unified Sensor 1.2.0.

## Settings

At the top of `SmartPlantMonitor.ino`:

| Setting | Default | What it does |
|---|---|---|
| `SOIL_DRY_MV`, `SOIL_WET_MV` | 2600, 1100 | Probe calibration. If yours reads lower when dry, just swap the numbers. |
| `WATER_BELOW_PCT` | 30 | Moisture that starts a watering. |
| `BURST_MS`, `SOAK_MS` | 4 s, 3 min | One watering, and the wait after it. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- Resistive soil probes corrode within weeks. Use a capacitive one.

## Licence

[MIT](LICENSE)
