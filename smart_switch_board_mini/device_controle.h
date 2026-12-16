
#ifndef DEVICE_CONTROLE_H
#define DEVICE_CONTROLE_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

/* ================= PINS ================= */

#define OUT1_PIN 5
#define OUT2_PIN 6
#define OUT3_PIN 7
#define OUT4_PIN 8

#define BTN1_PIN 1
#define BTN2_PIN 2
#define BTN3_PIN 3
#define BTN4_PIN 4

#define FAN_PIN    9
#define BTNFAN_PIN 10

/* ================= PWM ================= */

#define PWM_FREQ 5000
#define PWM_RES  8

/* ================= SERVER ================= */

extern WebServer server;

/* ================= STATE ================= */

bool SYSTEM_LOCK = false;

int fanSpeed = 0;
int fanStep = 0;

bool led1State = false;
bool led2State = false;
bool led3State = false;
bool led4State = false;

/* ================= BUTTON STATES ================= */

bool lastBtn1 = HIGH;
bool lastBtn2 = HIGH;
bool lastBtn3 = HIGH;
bool lastBtn4 = HIGH;
bool lastBtnfan = HIGH;

/* ================= OUTPUT CONTROL ================= */

void setOutput(int pin, bool state) {
  digitalWrite(pin, state ? HIGH : LOW);
}

void updateRelay(int relay, bool state) {

  if (SYSTEM_LOCK) return;

  switch (relay) {

    case 1:
      led1State = state;
      setOutput(OUT1_PIN, state);
      break;

    case 2:
      led2State = state;
      setOutput(OUT2_PIN, state);
      break;

    case 3:
      led3State = state;
      setOutput(OUT3_PIN, state);
      break;

    case 4:
      led4State = state;
      setOutput(OUT4_PIN, state);
      break;
  }
}

/* ================= FAN CONTROL ================= */

void updateFan(int value) {

  if (SYSTEM_LOCK) return;

  fanSpeed = constrain(value, 0, 255);

  if (fanSpeed == 0)
    fanStep = 0;
  else if (fanSpeed <= 64)
    fanStep = 1;
  else if (fanSpeed <= 128)
    fanStep = 2;
  else if (fanSpeed <= 192)
    fanStep = 3;
  else
    fanStep = 4;

  ledcWrite(FAN_PIN, fanSpeed);
}

/* ================= WEB PAGE ================= */

String devicePage() {

  return R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name='viewport' content='width=device-width, initial-scale=1.0'>
<style>
body{margin:0;font-family:Arial;background:#0f172a;color:white;text-align:center;}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:12px;padding:15px;}
.card{background:#1e293b;padding:15px;border-radius:12px;}
button{padding:8px;margin:5px;border:none;border-radius:8px;font-weight:bold;}
.on{background:#22c55e;color:white;}
.off{background:#ef4444;color:white;}
.slider-box{background:#1e293b;margin:10px;padding:15px;border-radius:12px;}
</style>
</head>
<body>

<h2>Board Smart Control Panel</h2>

<div class='grid'>

<div class='card'><h3>OUT1</h3>
<button class='on' onclick="fetch('/on1?t='+Date.now())">ON</button>
<button class='off' onclick="fetch('/off1?t='+Date.now())">OFF</button>
</div>

<div class='card'><h3>OUT2</h3>
<button class='on' onclick="fetch('/on2?t='+Date.now())">ON</button>
<button class='off' onclick="fetch('/off2?t='+Date.now())">OFF</button>
</div>

<div class='card'><h3>OUT3</h3>
<button class='on' onclick="fetch('/on3?t='+Date.now())">ON</button>
<button class='off' onclick="fetch('/off3?t='+Date.now())">OFF</button>
</div>

<div class='card'><h3>OUT4</h3>
<button class='on' onclick="fetch('/on4?t='+Date.now())">ON</button>
<button class='off' onclick="fetch('/off4?t='+Date.now())">OFF</button>
</div>

</div>

<div class='slider-box'>
<h3>FAN</h3>
<input type='range' min='0' max='255' value='0'
oninput="fetch('/fan?val='+this.value+'&t='+Date.now())">
</div>

</body>
</html>
)rawliteral";
}

/* ================= WEB HANDLERS ================= */

void handleRoot() {

  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");

  server.send(200, "text/html", devicePage());
}

void handleON1()  {
  updateRelay(1, true);
  server.send(200, "text/plain", "OK");
}

void handleOFF1() {
  updateRelay(1, false);
  server.send(200, "text/plain", "OK");
}

void handleON2()  {
  updateRelay(2, true);
  server.send(200, "text/plain", "OK");
}

void handleOFF2() {
  updateRelay(2, false);
  server.send(200, "text/plain", "OK");
}

void handleON3()  {
  updateRelay(3, true);
  server.send(200, "text/plain", "OK");
}

void handleOFF3() {
  updateRelay(3, false);
  server.send(200, "text/plain", "OK");
}

void handleON4()  {
  updateRelay(4, true);
  server.send(200, "text/plain", "OK");
}

void handleOFF4() {
  updateRelay(4, false);
  server.send(200, "text/plain", "OK");
}

void handleFan() {

  if (!SYSTEM_LOCK && server.hasArg("val")) {
    updateFan(server.arg("val").toInt());
  }

  server.send(200, "text/plain", "OK");
}

/* ================= DEVICE SERVER ================= */

void startDeviceServer() {

  server.stop();
  delay(100);

  Serial.println("Registering Device Routes...");

  server.on("/", HTTP_GET, handleRoot);

  server.on("/on1", HTTP_GET, handleON1);
  server.on("/off1", HTTP_GET, handleOFF1);

  server.on("/on2", HTTP_GET, handleON2);
  server.on("/off2", HTTP_GET, handleOFF2);

  server.on("/on3", HTTP_GET, handleON3);
  server.on("/off3", HTTP_GET, handleOFF3);

  server.on("/on4", HTTP_GET, handleON4);
  server.on("/off4", HTTP_GET, handleOFF4);

  server.on("/fan", HTTP_GET, handleFan);

  server.onNotFound(handleRoot);

  server.begin();

  Serial.println("Device Control Server Ready");
}

/* ================= INITIALIZATION ================= */

void initDevices() {

  pinMode(OUT1_PIN, OUTPUT);
  pinMode(OUT2_PIN, OUTPUT);
  pinMode(OUT3_PIN, OUTPUT);
  pinMode(OUT4_PIN, OUTPUT);

  digitalWrite(OUT1_PIN, LOW);
  digitalWrite(OUT2_PIN, LOW);
  digitalWrite(OUT3_PIN, LOW);
  digitalWrite(OUT4_PIN, LOW);

  pinMode(BTN1_PIN, INPUT_PULLUP);
  pinMode(BTN2_PIN, INPUT_PULLUP);
  pinMode(BTN3_PIN, INPUT_PULLUP);
  pinMode(BTN4_PIN, INPUT_PULLUP);
  pinMode(BTNFAN_PIN, INPUT_PULLUP);

  ledcAttach(FAN_PIN, PWM_FREQ, PWM_RES);
  ledcWrite(FAN_PIN, 0);

  WiFi.setSleep(false);

  Serial.println("Device Initialization Complete");
}

/* ================= PHYSICAL BUTTON CONTROL ================= */

void handleButtons() {

  if (SYSTEM_LOCK) return;

  static unsigned long lastScan = 0;

  if (millis() - lastScan < 50) return;

  lastScan = millis();

  bool b1 = digitalRead(BTN1_PIN);
  bool b2 = digitalRead(BTN2_PIN);
  bool b3 = digitalRead(BTN3_PIN);
  bool b4 = digitalRead(BTN4_PIN);
  bool bf = digitalRead(BTNFAN_PIN);

  // OUT1
  if (b1 == LOW && lastBtn1 == HIGH) {
    updateRelay(1, !led1State);
  }

  // OUT2
  if (b2 == LOW && lastBtn2 == HIGH) {
    updateRelay(2, !led2State);
  }

  // OUT3
  if (b3 == LOW && lastBtn3 == HIGH) {
    updateRelay(3, !led3State);
  }

  // OUT4
  if (b4 == LOW && lastBtn4 == HIGH) {
    updateRelay(4, !led4State);
  }

  // FAN STEP: 0 -> 64 -> 128 -> 192 -> 255 -> 0
  if (bf == LOW && lastBtnfan == HIGH) {

    fanStep = (fanStep + 1) % 5;

    const int speedValues[5] = {
      0, 64, 128, 192, 255
    };

    updateFan(speedValues[fanStep]);
  }

  lastBtn1 = b1;
  lastBtn2 = b2;
  lastBtn3 = b3;
  lastBtn4 = b4;
  lastBtnfan = bf;
}

#endif
