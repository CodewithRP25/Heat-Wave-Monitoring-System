# Heat Wave Monitoring System

A real-time environmental monitoring project that collects temperature and humidity readings from an ESP32, stores them in MongoDB, and displays the latest conditions in a web dashboard.

## Features

- ESP32-based temperature and humidity measurements with a DHT11 sensor
- Wi-Fi provisioning through WiFiManager
- API-key-protected sensor data submission
- MongoDB persistence with Express and Mongoose
- Responsive dashboard that refreshes every five seconds
- Normal, warning, and danger alerts at configurable temperature thresholds
- Local buzzer alerts for hot conditions
- Recent-reading history with the 20 most recent records

## Repository Structure

```text
Heat-Wave-Monitoring-System/
├── hardware/
│   ├── dht11_test/          # Serial-only DHT11 sensor test
│   ├── sensor_json_test/    # Prints sensor readings as JSON
│   └── wifi_test/           # ESP32 Wi-Fi, buzzer, and backend integration
└── software/
    ├── backend/
    │   ├── models/          # Mongoose sensor data schema
    │   ├── db.js            # MongoDB connection
    │   ├── server.js        # Express API and static dashboard server
    │   └── package.json
    └── frontend/
        └── index.html       # Dashboard UI
```

## System Overview

The ESP32 reads the DHT11 every 10 seconds and sends a JSON reading to the Express API over HTTPS. The API validates the API key and reading fields, then stores the record in MongoDB. The browser dashboard retrieves the latest 20 records and shows the newest reading.

```text
DHT11 -> ESP32 -> HTTPS POST /api/sensor-data -> MongoDB
                                                    |
                                            Express API
                                                    |
                                          Browser dashboard
```

## Hardware

### Components

- ESP32 development board
- DHT11 temperature and humidity sensor
- Active buzzer
- Breadboard and jumper wires

### Default Wiring

| Component | ESP32 pin |
|---|---|
| DHT11 data | GPIO 4 |
| Buzzer signal | GPIO 18 |
| DHT11 VCC | 3.3 V |
| DHT11 GND | GND |
| Buzzer GND | GND |

The buzzer threshold logic uses:

- **Warning:** 35 °C or above; one short beep pattern
- **Danger:** 40 °C or above; three short beep patterns
- **Offline:** no reading is younger than two minutes

Keep the firmware and dashboard threshold values aligned if they are changed.

## Firmware Setup

1. Install the Arduino IDE and add the ESP32 board package.
2. Install these Arduino libraries:
   - `DHT sensor library`
   - `Adafruit Unified Sensor`
   - `WiFiManager`
3. Open `hardware/wifi_test/wifi_test.ino`.
4. In the same directory, create `secrets.h` with the API key used by the backend:

   ```cpp
   #pragma once
   const char *apiKey = "replace-with-your-api-key";
   ```

5. Select an ESP32 board and the correct serial port, then upload the sketch.
6. On first boot, the ESP32 creates a Wi-Fi access point named `HeatWave-Setup`.
7. Connect to that access point and enter the local Wi-Fi credentials.

The dashboard and firmware are currently configured to use the hosted API at `https://heat-wave-monitoring-system.onrender.com/api/sensor-data`. To use a different server, change `serverUrl` in `wifi_test.ino`.

To clear saved Wi-Fi credentials, hold the ESP32 BOOT button while pressing reset.

The other sketches in `hardware/` are optional test programs:

- `dht11_test` verifies serial temperature and humidity readings.
- `sensor_json_test` verifies JSON-formatted output.
- `wifi_test` provides the complete backend-connected implementation.

## Backend Setup

### Requirements

- Node.js 20.19.0 or newer
- npm
- A MongoDB database, such as MongoDB Atlas

### Install

```bash
cd software/backend
npm install
```

Create `software/backend/.env`:

```dotenv
MONGODB_URL=mongodb+srv://<username>:<password>@<cluster>/<database>?retryWrites=true&w=majority
API_KEY=replace-with-your-api-key
PORT=3000
```

`PORT` is optional and defaults to `3000`.

Start the server:

```bash
node server.js
```

Open `http://localhost:3000` for the dashboard.

## API

### Health Check

```http
GET /api/health
```

Response:

```json
{
  "status": "OK"
}
```

### Get Recent Readings

```http
GET /api/sensor-data
```

Returns the 20 most recent sensor readings, sorted newest first.

### Add a Reading

```http
POST /api/sensor-data
Content-Type: application/json
x-api-key: replace-with-your-api-key
```

Example body:

```json
{
  "device_id": "ESP32_01",
  "temperature": 36.2,
  "humidity": 48.4
}
```

The backend accepts an optional `timestamp` ISO date string. If omitted, MongoDB applies `Date.now()` through the sensor data model.

| Status | Meaning |
|---|---|
| `201` | Reading saved |
| `400` | Missing or invalid fields |
| `401` | Invalid or missing API key |
| `500` | Database or server error |

## Deployment

The Express server is designed to serve both the API and the frontend from the same process. Its listening address uses `process.env.PORT`, so it can be deployed to Render or another Node.js hosting platform.

For deployment:

1. Set `MONGODB_URL` and `API_KEY` as environment variables.
2. Set the service root to `software/backend`.
3. Use `npm install` as the install command.
4. Use `node server.js` as the start command.
5. Point the ESP32 firmware `serverUrl` to the deployed `/api/sensor-data` endpoint.
6. Use the same API key in the backend environment and `hardware/wifi_test/secrets.h`.