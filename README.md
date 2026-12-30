# SmartBin

ESP32 smart waste-bin firmware that sorts wet/dry waste by tilting a servo flap via a Wi-Fi web interface.

## What it is

This project runs on an ESP32 and turns it into a small smart waste-bin controller:

- The ESP32 creates a Wi-Fi access point (`SmartBin`).
- It serves a web app (from LittleFS) that opens on your phone/browser.
- The web app sends a classification result over WebSocket (`WET`, `DRY`, or `UNK`).
- The ESP32 tilts a servo-mounted flap toward the wet or dry side, then returns it to level.

The classification decision is made on the phone/web page side (the UI includes a demo mode and model-loading support).

## Hardware

- ESP32 dev board (`esp32dev`)
- 1x servo motor (flap)

### Default wiring

| Connection | Pin/Note |
|---|---|
| Servo signal | `GPIO 21` |
| Built-in status LED | `GPIO 2` (on while flap is tilted) |
| Servo GND | Shared with ESP32 GND |

## Project structure

```text
.
├── platformio.ini      # PlatformIO config (ESP32 + Arduino)
├── src/main.cpp        # ESP32 firmware (Wi-Fi AP, WebSocket, servo control)
└── data/
    ├── index.html      # Web UI served by the ESP32
    └── tf.min.js.gz    # Bundled TensorFlow.js asset for the web UI
```

## Requirements

- [PlatformIO](https://platformio.org/) (VS Code extension or PlatformIO Core CLI)
- USB cable/driver for your ESP32 board

## Run

1. **Clone the repo**

   ```bash
   git clone https://github.com/shubham-skp/SmartBin.git
   cd SmartBin
   ```

2. **Build the firmware**

   ```bash
   pio run
   ```

3. **Upload the web files to LittleFS** (required, serves `data/index.html`)

   ```bash
   pio run -t uploadfs
   ```

4. **Upload the firmware**

   ```bash
   pio run -t upload
   ```

5. **Open the serial monitor** (optional, for logs)

   ```bash
   pio device monitor -b 115200
   ```

## Usage

1. Power the ESP32.
2. Connect your phone/laptop to the Wi-Fi network:
   - **SSID:** `SmartBin`
   - **Password:** `wastebin123`
3. Open `http://192.168.4.1` in a browser.
4. Use the web UI to start the camera / classify, or use the manual **Open wet lid** / **Open dry lid** buttons.
5. The ESP32 receives the result over `/ws` and tilts the flap:
   - `WET` -> wet side
   - `DRY` -> dry side
   - `UNK` -> no action

## Configuration

Tune these values in [`src/main.cpp`](src/main.cpp):

- `AP_SSID` / `AP_PASS` — Wi-Fi access point name and password
- `SERVO_PIN` — servo signal pin
- `CENTER_ANGLE` / `WET_ANGLE` / `DRY_ANGLE` — flap positions (swap wet/dry if reversed)
- `TILT_MS` — how long the flap stays tilted
- `COOLDOWN_MS` — delay before accepting the next command

## Notes

- If the web page does not load, make sure you ran `pio run -t uploadfs`.
- Default AP credentials are for local/demo use — change them before real deployment.
