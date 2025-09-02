#include <WiFi.h>
#include <WebServer.h>

const char* ap_ssid = "ESP32-MOTOR";
const char* ap_password = "zapDrats";

// Motor control pins
#define IN1 17
#define IN2 16

// Limit switch pin (active LOW when pressed)
#define LIMIT_SWITCH_PIN 25

WebServer server(80);

// Motor state
char lastDirection = 'n';  // 'u' = up, 'd' = down, 'n' = none
bool moving = false;

// Debounce handling
bool switchPrevState = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void stopMotor() {
  Serial.println("STOPPING");
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  moving = false;
}

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(LIMIT_SWITCH_PIN, INPUT_PULLUP);

  // Start AP
  WiFi.softAP(ap_ssid, ap_password);
  Serial.print("ESP32 AP IP: ");
  Serial.println(WiFi.softAPIP());

  // Web routes
  server.on("/", []() {
    String html = R"rawliteral(
      <!DOCTYPE html>
      <html><head><meta name="viewport" content="width=device-width, initial-scale=1">
      <style>
        body { text-align: center; font-family: Arial; margin-top: 50px; }
        .btn { font-size: 60px; padding: 30px 60px; margin: 20px;
               cursor: pointer; border-radius: 12px; border: none;
               background-color: #4CAF50; color: white; }
        .stop-btn { background-color: #f44336; }
      </style></head>
      <body>
        <h1>ESP32 Motor Control</h1>
        <button class='btn' onclick="fetch('/forward')">&#x2B06;</button><br>
        <button class='btn' onclick="fetch('/backward')">&#x2B07;</button><br>
        <button class='btn stop-btn' onclick="fetch('/stop')">STOP</button>
      </body></html>
    )rawliteral";
    server.send(200, "text/html", html);
  });

  server.on("/forward", []() {
    if (lastDirection != 'u') {
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
      lastDirection = 'u';
      moving = true;
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/backward", []() {
    if (lastDirection != 'd') {
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      lastDirection = 'd';
      moving = true;
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/stop", []() {
    stopMotor();
    if (moving) {
    lastDirection = 'n';
    moving = false;
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.begin();
}

void loop() {
  server.handleClient();

  // Read limit switch
  bool switchState = digitalRead(LIMIT_SWITCH_PIN) == LOW;

  if (switchState && !switchPrevState) {
    unsigned long now = millis();
    if (now - lastDebounceTime > debounceDelay) {
      stopMotor();  // Stop motor on confirmed press
      Serial.println("Limit switch triggered (loop)");
      moving = false;
      lastDebounceTime = now;
    }
  }

  switchPrevState = switchState;
}
