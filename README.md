# Water and Air Quality Logger

Floating station that measures water temperature, dissolved solids, air temperature, humidity and air quality, and logs them.

**Board:** ESP32-C3 Super Mini (ESP32C3 Dev Module)

## Photos

![Water and Air Quality Logger photo](images/photo.png)

## Circuit diagram

![Water and Air Quality Logger circuit diagram](images/circuit.png)

## How it works

- Reads all sensors every 2 seconds for the live dashboard.
- Saves a snapshot every minute to flash memory, so the history survives a restart.
- Works offline: the ESP32 makes its own WiFi network with a sign-in style page.
- Offers a JSON API and a CSV export.

## Wiring

| Part | Part pin | GPIO |
|---|---|---|
| DS18B20 water temperature | DATA | 4 |
| DHT11 air temperature and humidity | DATA | 5 |
| TDS probe | Analog out | 1 |
| MQ135 air quality | Analog out | 0 |

Also connect power and ground for every part.

## Libraries

Use the esp32 board package by Espressif, version 3.x.

Install these from the Arduino Library Manager:

- OneWire
- DallasTemperature
- DHT sensor library (Adafruit)

## Setup

1. Open [`water-and-air-quality-logger.ino`](water-and-air-quality-logger.ino) in the Arduino IDE and choose the board.
2. Replace these values in the code with your own:
   - `CHANGE_ME_1234` (the password for the network this device makes, at least 8 characters)
3. Upload the sketch and open the Serial Monitor to check that it starts.
