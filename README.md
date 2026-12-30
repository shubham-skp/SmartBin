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

## Requirements

- [PlatformIO Core CLI](https://docs.platformio.org/en/latest/core/installation/index.html) (`pio` binary)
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

### Camera blocked on HTTP pages

Browsers treat `getUserMedia` (camera access) as a secure-context feature, so on plain `http://192.168.4.1` the page may show a camera-inaccessible error. To allow the camera on this local HTTP address:

- **Chrome on Android (or Chrome/Chromium on a laptop):**
  1. Open `chrome://flags/#unsafely-treat-insecure-origin-as-secure` (or open `chrome://flags` and search for `unsafely treat insecure origin as secure`).
  2. In the origin text box, enter `http://192.168.4.1`.
  3. Set the flag to **Enabled** and tap **Relaunch**.
  4. Make sure you are connected to the `SmartBin` Wi-Fi, reload `http://192.168.4.1`, tap **Start camera**, and allow camera permission.
  - Other Chromium-based browsers have the same flag under their own scheme (e.g. `edge://flags`, `brave://flags`).

## Configuration

Tune these values in [`src/main.cpp`](src/main.cpp):

- `AP_SSID` / `AP_PASS` - Wi-Fi access point name and password
- `SERVO_PIN` - servo signal pin
- `CENTER_ANGLE` / `WET_ANGLE` / `DRY_ANGLE` - flap positions (swap wet/dry if reversed)
- `TILT_MS` - how long the flap stays tilted
- `COOLDOWN_MS` - delay before accepting the next command

## Notes

- If the web page does not load, make sure you ran `pio run -t uploadfs`.
- Default AP credentials are for local/demo use - change them before real deployment.
