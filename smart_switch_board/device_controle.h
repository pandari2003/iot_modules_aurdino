#ifndef DEVICE_CONTROL_H
#define DEVICE_CONTROL_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ArduinoJson.h>
extern WebServer server;

/************ FIREBASE url************/
#define FIREBASE_HOST "https://esp32-c3-70289-default-rtdb.firebaseio.com/"

WiFiClientSecure client;

/************ PINS delarare ************/
#define OUT_L1 8
#define OUT_L2 7
#define OUT_L3 6
#define OUT_L4 5
//#define OUT_L5 39
//#define OUT_L6 40
//#define OUT_L7 41
//#define OUT_L8 42

#define BTN_L1 1
#define BTN_L2 2
#define BTN_L3 3
#define BTN_L4 4
///#define BTN_L5 16
//#define BTN_L6 15
//#define BTN_L7 7
//#define BTN_L8 6

#define OUT_F1  9
#define OUT_F2  21

#define BTN_F1 10
#define BTN_F2 5

#define TOTAL_OUT_L 8

#define PWM_FREQ 5000
#define PWM_RES  8

/************ STATES ************/
bool outState[TOTAL_OUT_L] = {0};
bool lastBtn[TOTAL_OUT_L] = {HIGH,HIGH,HIGH,HIGH,HIGH,HIGH,HIGH,HIGH};

bool lastFan1Btn = HIGH;
bool lastFan2Btn = HIGH;
int fan1Step = 0;
int fan2Step = 0;

bool needUpdate[TOTAL_OUT_L] = {0};   
bool fan1NeedUpdate = false;   
bool fan2NeedUpdate = false;          
int fan1ValueToSend = 0;                 
int fan2ValueToSend = 0;

#define LOCAL_CONTROL_DELAY 100  // .2 sec

/****************current sensor defining***************/

#define SENSOR_PIN 0        //  change if needed (ADC pin)
#define ADC_REF 3.3
#define ADC_RES 4095
float sensitivity = 185.0;   // ACS712 5A = 185 mV/A
float offsetVoltage = 1.65;
#define CURRENT_LIMIT 2.0    //  2 Amps limit change here
bool overloadActive = false;

/*queue for update */
struct UpdateQueue {
  int index;
  bool value;
};
UpdateQueue queue[10];
int queueSize = 0;

bool localControlActive = false;
unsigned long localControlTime = 1;

/************ HTML PAGE ************/
String devicePage() {
    return String(R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
    <title>Smart Control Panel</title>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
    body{font-family:Arial;margin:0;background:#0f172a;color:white;text-align:center;}
    h2{margin-top:20px;color:#38bdf8;}
    .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:12px;padding:15px;}
    .card{background:#1e293b;padding:15px;border-radius:12px;}
    button{padding:8px;margin:5px;border:none;border-radius:8px;font-weight:bold;}
    .on{background:#22c55e;color:white;}
    .off{background:#ef4444;color:white;}
    .slider-box{background:#1e293b;margin:10px;padding:15px;border-radius:12px;}
    </style>
    </head>

    <body>

    <h2> Smart Control Panel</h2>

    <div class="grid" id="buttons"></div>

    <div class="slider-box">
    <h3>F1 FAN1 Control</h3>
    <input type="range" min="0" max="255" value="0" oninput="fan1(this.value)">
    <p id="fan1val">0%</p>
    </div>

    <div class="slider-box">
    <h3>F2 FAN2 Control</h3>
    <input type="range" min="0" max="255" value="0" oninput="fan2(this.value)">
    <p id="fan2val">0%</p>
    </div>

    <script type="module">

    import { initializeApp } from "https://www.gstatic.com/firebasejs/10.7.1/firebase-app.js";
    import { getDatabase, ref, set } from "https://www.gstatic.com/firebasejs/10.7.1/firebase-database.js";

    const firebaseConfig = {
        apiKey: "AIzaSyCfMFnVHJHUp55aVb1WNT8kQCyWjypiwJ8",
        authDomain: "esp32-c3-70289.firebaseapp.com",
        databaseURL: "https://esp32-c3-70289-default-rtdb.firebaseio.com",
        projectId: "esp32-c3-70289",
        storageBucket: "esp32-c3-70289.firebasestorage.app",
        messagingSenderId: "951645057066",
        appId: "1:951645057066:web:7a650a5d4d0215f5b8d353",
      
    };

    const app = initializeApp(firebaseConfig);
    const db = getDatabase(app);

    const container = document.getElementById("buttons");

    for (let i = 1; i <= 8; i++) {
    container.innerHTML += `
    <div class="card">
    <h3>OUT${i}</h3>
    <button class="on" onclick="on(${i})">ON</button>
    <button class="off" onclick="off(${i})">OFF</button>
    </div>`;
    }

    window.on = (n)=>{ set(ref(db,"device/out"+n),true); }
    window.off = (n)=>{ set(ref(db,"device/out"+n),false); }

    window.fan1 = (val)=>{
    document.getElementById("fan1val").innerText = val+"%";
    set(ref(db,"device/fan1"),Number(val));
    }
    window.fan2 = (val)=>{
    document.getElementById("fan2val").innerText = val+"%";
    set(ref(db,"device/fan2"),Number(val));
    }

    </script>

    </body>
    </html>
)rawliteral");
}

/************ FIREBASE ************/

bool firebaseGet(String path) {
  if (WiFi.status() != WL_CONNECTED) return false;
  //client.setInsecure();
  HTTPClient https;
  String url = String(FIREBASE_HOST) + path + ".json";
  https.begin(client, url);
  https.setReuse(false);
  https.setTimeout(1000);  
  int code = https.GET();
  bool val = false;

  if (code == 200) {
    val = (https.getString() == "true"); 
  }

  https.end();
  yield();
  return val;
}
/*-------------------set---------*/
void firebaseSet(String path, bool value) {
  //client.setInsecure();
  HTTPClient https;
  String url = String(FIREBASE_HOST) + path + ".json";
  https.begin(client, url);
  https.setReuse(false);
  https.setTimeout(1000);  
  https.addHeader("Content-Type", "application/json");
  https.PUT(value ? "true" : "false");
  https.end();
  yield();
}
void firebaseSetInt(String path, int value) {
  //client.setInsecure();
  HTTPClient https;
  String url = String(FIREBASE_HOST) + path + ".json";
  https.begin(client, url);
  https.setReuse(false);
  https.setTimeout(1000);
  https.addHeader("Content-Type", "application/json");
  https.PUT(String(value));   //  send number
  https.end();
  yield();
}

/************ FIREBASE SYNC ************/
void firebaseReadFast()
{
    if (WiFi.status() != WL_CONNECTED) return;

    // Don't read immediately after local button press
    if (localControlActive &&
        millis() - localControlTime < LOCAL_CONTROL_DELAY)
    {
        return;
    }

    localControlActive = false;

    // Don't read while updates are waiting to be sent
    if (queueSize > 0 || fan1NeedUpdate || fan2NeedUpdate){ return; }

    static unsigned long lastRead = 0;
    if (millis() - lastRead < 80) return;
    lastRead = millis();

    HTTPClient https;

    String url = String(FIREBASE_HOST) + "/device.json?ts=" + String(millis());

    https.begin(client, url);
    https.setReuse(false);
    https.setTimeout(1000);

    int code = https.GET();

    if (code == HTTP_CODE_OK)
    {
        String payload = https.getString();

        StaticJsonDocument<512> doc;

        DeserializationError error = deserializeJson(doc, payload);

        if (!error)
        {
            bool out1 = doc["out1"] | false;
            bool out2 = doc["out2"] | false;
            bool out3 = doc["out3"] | false;
            bool out4 = doc["out4"] | false;
            bool out5 = doc["out5"] | false;
            bool out6 = doc["out6"] | false;
            bool out7 = doc["out7"] | false;
            bool out8 = doc["out8"] | false;
            int fan1 = doc["fan1"] | 0;
            int fan2 = doc["fan2"] | 0;

            bool values[8] = {out1, out2, out3, out4,out5, out6, out7, out8};
            int pins[8] = {OUT_L1, OUT_L2, OUT_L3, OUT_L4,OUT_L5, OUT_L6, OUT_L7, OUT_L8};

            for (int i = 0; i < 8; i++)
            {
                if (values[i] != outState[i])
                {
                    outState[i] = values[i];
                    digitalWrite(pins[i], values[i]);
                }
            }

            static int lastFan1 = -1;
            if(lastFan1 != fan1)
            {
                ledcWrite(OUT_F1, fan1);

                fan1ValueToSend = fan1;
                fan1NeedUpdate = false;
                if (fan1 == 0)
                    fan1Step = 0;
                else if (fan1 <= 64)
                    fan1Step = 1;
                else if (fan1 <= 128)
                    fan1Step = 2;
                else if (fan1 <= 192)
                    fan1Step = 3;
                else
                    fan1Step = 4;

                lastFan1 = fan1;
            }
            
            static int lastFan2 = -1;
            if(lastFan2 != fan2)
            {
                ledcWrite(OUT_F2, fan2);

                fan2ValueToSend = fan2;
                fan2NeedUpdate = false;
                if (fan2 == 0)
                    fan2Step = 0;
                else if (fan2 <= 64)
                    fan2Step = 1;
                else if (fan2 <= 128)
                    fan2Step = 2;
                else if (fan2 <= 192)
                    fan2Step = 3;
                else
                    fan2Step = 4;

                lastFan2 = fan2;
            }
        }
    }

    https.end();
}
/***********firebase update**********/
void sendFirebaseUpdates() {

  if (WiFi.status() != WL_CONNECTED) return;

  static unsigned long lastSend = 0;
  if (millis() - lastSend < 20) return;
  lastSend = millis();

  //  OUTPUT QUEUE
  if (queueSize > 0) {
    UpdateQueue item = queue[0];
    for (int i = 0; i < queueSize - 1; i++) {
      queue[i] = queue[i + 1];
    }
    queueSize--;
    firebaseSet("/device/out" + String(item.index + 1), item.value);
    return;
  }

  //  FAN1 UPDATE
  if (fan1NeedUpdate) {
    firebaseSetInt("/device/fan1", fan1ValueToSend);
    fan1NeedUpdate = false;
  }
  if (fan2NeedUpdate) {
    firebaseSetInt("/device/fan2", fan2ValueToSend);
    fan2NeedUpdate = false;
  }
}
/************ BUTTON CONTROL ************/
void handleButtons() {

  if (overloadActive) return;

  int btnPins[TOTAL_OUT_L] = {BTN_L1, BTN_L2, BTN_L3, BTN_L4, BTN_L5, BTN_L6, BTN_L7, BTN_L8};
  int outPins[TOTAL_OUT_L] = {OUT_L1, OUT_L2, OUT_L3, OUT_L4, OUT_L5, OUT_L6, OUT_L7, OUT_L8};

  static unsigned long lastPress[TOTAL_OUT_L] = {0};
  for (int i = 0; i < TOTAL_OUT_L; i++) {
    bool cur = digitalRead(btnPins[i]);
    
    if (lastBtn[i] == HIGH && cur == LOW && millis() - lastPress[i] > 40) {
      lastPress[i] = millis();

      //  INSTANT OUTPUT
      outState[i] = !outState[i];
      digitalWrite(outPins[i], outState[i]);

      //  LOCAL PRIORITY
      localControlActive = true;
      localControlTime = millis();

      //  ADD TO QUEUE
      if (queueSize < 10) {
        queue[queueSize++] = {i, outState[i]};
      }
    }

    lastBtn[i] = cur;
  }
}
/************ FAN1 BUTTON ************/
void handleFanButton()
{
    if (overloadActive) return;

    int levels[5] = {0, 64, 128, 192, 255};

    bool cur  = digitalRead(BTN_F1);
    bool cur2 = digitalRead(BTN_F2);

    static unsigned long lastPressFan1 = 0;
    static unsigned long lastPressFan2 = 0;

    if (lastFan1Btn == HIGH &&
        cur == LOW &&
        millis() - lastPressFan1 > 100)
    {
        lastPressFan1 = millis();

        fan1Step = (fan1Step + 1) % 5;

        int val = levels[fan1Step];

        ledcWrite(OUT_F1, val);

        localControlActive = true;
        localControlTime = millis();

        fan1NeedUpdate = true;
        fan1ValueToSend = val;
    }

    if (lastFan2Btn == HIGH &&
        cur2 == LOW &&
        millis() - lastPressFan2 > 100)
    {
        lastPressFan2 = millis();

        fan2Step = (fan2Step + 1) % 5;

        int val = levels[fan2Step];

        ledcWrite(OUT_F2, val);

        localControlActive = true;
        localControlTime = millis();

        fan2NeedUpdate = true;
        fan2ValueToSend = val;
    }

    lastFan1Btn = cur;
    lastFan2Btn = cur2;
}
/************ SERVER ************/
void handleRoot()
{
    server.sendHeader("Cache-Control","no-cache,no-store,must-revalidate");
    server.sendHeader("Pragma","no-cache");
    server.sendHeader("Expires","-1");

    server.send(200,"text/html",devicePage());
}
bool deviceServerStarted = false;

void startDeviceServer()
{
    server.stop();
    delay(200);

    deviceServerStarted = false;

    server.on("/", handleRoot);

    server.begin();

    deviceServerStarted = true;

    Serial.println("Device Server Started");
}

/************ INIT ************/
void initDevices(){
  int outPins[TOTAL_OUT_L]={OUT_L1,OUT_L2,OUT_L3,OUT_L4,OUT_L5,OUT_L6,OUT_L7,OUT_L8};
  int btnPins[TOTAL_OUT_L]={BTN_L1,BTN_L2,BTN_L3,BTN_L4,BTN_L5,BTN_L6,BTN_L7,BTN_L8};
  for(int i=0;i<TOTAL_OUT_L;i++){
    pinMode(outPins[i],OUTPUT);
    digitalWrite(outPins[i],LOW);
    pinMode(btnPins[i],INPUT_PULLUP);
}
  pinMode(BTN_F1, INPUT_PULLUP);
  ledcAttach(OUT_F1, PWM_FREQ, PWM_RES);
  ledcWrite(OUT_F1, 0);

  pinMode(BTN_F2, INPUT_PULLUP);
  ledcAttach(OUT_F2, PWM_FREQ, PWM_RES);
  ledcWrite(OUT_F2, 0);

  pinMode(SENSOR_PIN, INPUT);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
}
/*********overloade check********/

void checkCurrent() {
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck < 200) return;   
  lastCheck = millis();

  float avgAdc = 0;
  int samples = 5;
  for (int i = 0; i < samples; i++) {
    avgAdc += analogRead(SENSOR_PIN);
  }
  avgAdc /= samples;
  float voltage = (avgAdc * ADC_REF) / ADC_RES;
  float current = ((voltage - offsetVoltage) * 1000.0) / sensitivity;

  if (current > CURRENT_LIMIT) {

    if (!overloadActive) {   
      overloadActive = true;
      // OUTPUTS oFF
      int pins[TOTAL_OUT_L] = {OUT_L1, OUT_L2, OUT_L3, OUT_L4, OUT_L5, OUT_L6, OUT_L7, OUT_L8};

      for (int i = 0; i < TOTAL_OUT_L; i++) {
        outState[i] = false;
        digitalWrite(pins[i], LOW);

        if (WiFi.status() == WL_CONNECTED) {
          firebaseSet("/device/out" + String(i+1), false);
        }
      }
      // FAN1 off
      ledcWrite(OUT_F1, 0);
      ledcWrite(OUT_F2, 0);
      if (WiFi.status() == WL_CONNECTED) {
        firebaseSetInt("/device/fan1", 0);
        firebaseSetInt("/device/fan2", 0);
      }
    }
  }
  else {
    overloadActive = false;   // safe for now 
  }
}
#endif