// Smart waste bin: ESP32 firmware (one servo, tilting flap, phone decides)
//
// What it does:
//   1. Starts its own Wi-Fi network (access point) called "SmartBin".
//   2. Serves the web page (data/index.html) from the ESP32's flash memory.
//   3. Listens on a WebSocket at /ws for plain-text messages from the phone:
//        WET -> tilt the flap to the wet side
//        DRY -> tilt the flap to the dry side
//        UNK -> not sure, do nothing
//   4. Holds the tilt for a moment, then returns the flap to the middle.
//
// Wiring (change the pin below if yours is different):
//   Servo signal   -> GPIO 25
//   Servo power (red) -> separate 5-6V supply (buck converter), NOT the ESP32 pin
//   Servo ground, supply ground and ESP32 GND must all be joined together.
//
// The servo sits in the middle of the flap. At CENTER_ANGLE the flap is level (closed).
// WET_ANGLE tilts it one way and DRY_ANGLE tilts it the other way.

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>

// ---- Pins ---------------------------------------------------------------
#define LED_PIN    2    // built-in LED: on while the flap is tilted
#define SERVO_PIN  21

// ---- Settings (tune these) ----------------------------------------------
const char* AP_SSID = "SmartBin";
const char* AP_PASS = "wastebin123";          // at least 8 characters

const int CENTER_ANGLE = 90;                  // flap level
const int WET_ANGLE    = 40;                  // tilt toward the wet chamber
const int DRY_ANGLE    = 140;                 // tilt toward the dry chamber
                                              // swap the two numbers if the sides are reversed

const unsigned long TILT_MS      = 2000;      // how long the flap stays tilted
const unsigned long COOLDOWN_MS  = 1500;      // commands are ignored for this long afterwards

// ---- Globals ------------------------------------------------------------
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
Servo flapServo;

enum State { IDLE, TILTED, COOLDOWN };
State state = IDLE;
unsigned long stateSince = 0;

// Set by the WebSocket callback, handled in loop() so servo work never blocks Wi-Fi.
volatile char pendingCmd = 0;   // 'W' wet, 'D' dry, 'U' unsure

void setState(State s) {
  state = s;
  stateSince = millis();
}

// ---- Flap ---------------------------------------------------------------
void centerFlap() {
  flapServo.write(CENTER_ANGLE);
  digitalWrite(LED_PIN, LOW);
}

void tiltFlap(char which) {
  if (which == 'W') {
    flapServo.write(WET_ANGLE);
    Serial.println("Tilting to the WET side");
    ws.textAll("WET side");
  } else {
    flapServo.write(DRY_ANGLE);
    Serial.println("Tilting to the DRY side");
    ws.textAll("DRY side");
  }
  digitalWrite(LED_PIN, HIGH);
  setState(TILTED);
}

// ---- WebSocket ----------------------------------------------------------
void onWsEvent(AsyncWebSocket* s, AsyncWebSocketClient* client, AwsEventType type,
               void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("Phone connected (id %u)\n", client->id());
  } else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("Phone disconnected (id %u)\n", client->id());
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
      String msg;
      msg.reserve(len);
      for (size_t i = 0; i < len; i++) msg += (char)data[i];
      msg.trim();
      msg.toUpperCase();
      Serial.println("Phone says: " + msg);
      if (msg == "WET") pendingCmd = 'W';
      else if (msg == "DRY") pendingCmd = 'D';
      else if (msg == "UNK") pendingCmd = 'U';
    }
  }
}

// ---- Setup --------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_PIN, OUTPUT);

  ESP32PWM::allocateTimer(0);
  flapServo.setPeriodHertz(50);
  flapServo.attach(SERVO_PIN, 500, 2400);
  centerFlap();

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS failed to start");
  } else if (!LittleFS.exists("/index.html")) {
    Serial.println("index.html not found. Run: pio run -t uploadfs");
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("Wi-Fi network: ");
  Serial.print(AP_SSID);
  Serial.print("  Open http://");
  Serial.println(WiFi.softAPIP());

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
  server.onNotFound([](AsyncWebServerRequest* request) {
    request->send(404, "text/plain", "Not found");
  });
  server.begin();

  setState(IDLE);
}

// ---- Main loop ----------------------------------------------------------
void loop() {
  ws.cleanupClients();

  char cmd = pendingCmd;
  pendingCmd = 0;

  switch (state) {
    case IDLE:
      if (cmd == 'W' || cmd == 'D') {
        tiltFlap(cmd);
      } else if (cmd == 'U') {
        Serial.println("Phone is not sure. Flap stays level.");
      }
      break;

    case TILTED:                              // commands are ignored while tilted
      if (millis() - stateSince >= TILT_MS) {
        centerFlap();
        Serial.println("Flap back to the middle");
        ws.textAll("Flap level");
        setState(COOLDOWN);
      }
      break;

    case COOLDOWN:
      if (millis() - stateSince >= COOLDOWN_MS) {
        setState(IDLE);
      }
      break;
  }
}