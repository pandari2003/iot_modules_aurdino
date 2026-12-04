#include <WiFi.h>
#include <WebServer.h>
#include <BluetoothSerial.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// =========================================================================
// 1. WI-FI & BLUETOOTH CONFIGURATION (Edit your Wi-Fi name & password)
// =========================================================================
const char* WIFI_SSID = "Telezer_J";
const char* WIFI_PASSWORD = "Telezer12";
const char* BT_DEVICE_NAME = "water-parameter-check";

WebServer server(80);
BluetoothSerial SerialBT;

// =========================================================================
// 2. HARDWARE PINS & SENSOR OBJECTS
// =========================================================================
#define ONE_WIRE_BUS 4  // DS18B20 Data pin connected to GPIO 4 (with 4.7k pull-up)

Adafruit_ADS1115 ads;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);

// =========================================================================
// 3. CALIBRATION CONSTANTS (Adjust after testing in buffer solutions)
// =========================================================================
float doCalVoltage_mV = 1600.0;  // mV reading of DO probe in 100% saturated air/water at 25C
float ecKValue = 1.00;           // Adjust using 1413 uS/cm calibration solution
float phNeutralVolts = 2.50;     // Adjust PH-4502C pot until pH 7.0 buffer reads 2.50V
float phSlope = -5.70;           // Adjust slope using pH 4.0 buffer

// =========================================================================
// 4. GLOBAL DATA STRUCTURE & TIMERS (20-Second Update + 1-Hour DO Tracker)
// =========================================================================
struct PondData {
  // 4 Direct Readings
  float do_mgL;
  float temp_C;
  float ec_uScm;
  float ph;

  // 8 Calculated Parameters
  float do_sat_pct;
  float tds_ppm;
  float salinity_ppt;
  float toxic_nh3_pct;
  float resistivity_kOhm;
  float density_kgm3;
  float do_drop_rate;
  float hrs_to_danger;
  float wqi_score;
};

PondData pond;

unsigned long lastUpdateMs = 0;
const unsigned long UPDATE_INTERVAL_MS = 20000;  // 20 seconds

unsigned long lastHourMs = 0;
float doOneHourAgo = -1.0;

// =========================================================================
// 5. SENSOR READING & 8-PARAMETER CALCULATION ENGINE
// =========================================================================
void updateAllParameters() {
  // --- A. Read Water Temperature (DS18B20) ---
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C || t < -10.0 || t > 60.0) {
    t = 28.0;  // Safe fallback if probe is momentarily disconnected
  }
  pond.temp_C = t;

  // --- B. Average 10 Samples from ADS1115 (Eliminates Water Noise) ---
  float sumDO = 0, sumEC = 0, sumPH = 0;
  for (int i = 0; i < 10; i++) {
    sumDO += ads.computeVolts(ads.readADC_SingleEnded(0)) * 1000.0;  // Channel A0: DO (mV)
    sumEC += ads.computeVolts(ads.readADC_SingleEnded(1)) * 1000.0;  // Channel A1: EC (mV)
    sumPH += ads.computeVolts(ads.readADC_SingleEnded(2));           // Channel A2: pH (V)
    delay(20);
  }
  float vDO_mV = sumDO / 10.0;
  float vEC_mV = sumEC / 10.0;
  float vPH_V = sumPH / 10.0;

  // --- C. Direct Electrical Conductivity (Temperature Compensated to 25C) ---
  float tempCoeff = 1.0 + 0.02 * (pond.temp_C - 25.0);
  float ecRaw = (vEC_mV / 1000.0) * 1000.0 * ecKValue;  // Scale per EC probe curve
  pond.ec_uScm = max(0.0f, ecRaw / tempCoeff);

  // --- D. Direct pH (0 - 14) ---
  float rawPH = 7.0 + ((phNeutralVolts - vPH_V) * phSlope);
  pond.ph = constrain(rawPH, 0.0, 14.0);

  // --- E. Calc 2 & 3: TDS (ppm) & Salinity (ppt) ---
  pond.tds_ppm = pond.ec_uScm * 0.55;
  pond.salinity_ppt = pond.ec_uScm * 0.0005;

  // --- F. Direct DO (mg/L) & Calc 1: DO % Saturation ---
  // Benson & Krause freshwater 100% saturation polynomial (adjusted for salinity)
  float maxDO = 14.652 - (0.41022 * pond.temp_C)
                + (0.007991 * pond.temp_C * pond.temp_C)
                - (0.000077774 * pond.temp_C * pond.temp_C * pond.temp_C);
  maxDO = maxDO * (1.0 - (0.00535 * pond.salinity_ppt));  // Salinity adjustment

  pond.do_mgL = max(0.0f, (vDO_mV / doCalVoltage_mV) * maxDO);
  pond.do_sat_pct = (maxDO > 0) ? (pond.do_mgL / maxDO) * 100.0 : 0.0;

  // --- G. Calc 4: Toxic Un-Ionized Ammonia Fraction (% NH3) ---
  float pKa = 0.09018 + (2729.92 / (273.15 + pond.temp_C));
  pond.toxic_nh3_pct = 100.0 / (1.0 + pow(10.0, (pKa - pond.ph)));

  // --- H. Calc 5: Water Resistivity (kOhm-cm) ---
  pond.resistivity_kOhm = (pond.ec_uScm > 0.1) ? (1000.0 / pond.ec_uScm) : 999.9;

  // --- I. Calc 6: Water Density (kg/m3) ---
  float rho0 = 999.842594
               + (0.06793952 * pond.temp_C)
               - (0.00909529 * pond.temp_C * pond.temp_C)
               + (0.0001001685 * pond.temp_C * pond.temp_C * pond.temp_C);
  pond.density_kgm3 = rho0 + (0.824493 * pond.salinity_ppt);

  // --- J. Calc 7: DO Drop Rate (mg/L/hr) & Crash Prediction ---
  if (doOneHourAgo < 0.0) {
    doOneHourAgo = pond.do_mgL;  // Initialize on first boot
  }
  if (millis() - lastHourMs >= 3600000UL) {  // Every 1 hour (3,600,000 ms)
    pond.do_drop_rate = doOneHourAgo - pond.do_mgL;
    doOneHourAgo = pond.do_mgL;
    lastHourMs = millis();
  } else {
    pond.do_drop_rate = doOneHourAgo - pond.do_mgL;
  }

  if (pond.do_drop_rate > 0.05 && pond.do_mgL > 3.0) {
    pond.hrs_to_danger = (pond.do_mgL - 3.0) / pond.do_drop_rate;
  } else {
    pond.hrs_to_danger = 99.9;  // Safe / stable / rising
  }

  // --- K. Calc 8: Pond Health Score / WQI (0 - 100%) ---
  float sDO = constrain((pond.do_mgL / 6.0) * 100.0, 0.0, 100.0);
  float sPH = constrain(100.0 - (abs(pond.ph - 7.5) * 40.0), 0.0, 100.0);
  float sTemp = constrain(100.0 - (abs(pond.temp_C - 28.0) * 10.0), 0.0, 100.0);
  float sTDS = constrain(100.0 - (abs(pond.tds_ppm - 250.0) * 0.15), 0.0, 100.0);

  pond.wqi_score = (sDO * 0.40) + (sPH * 0.25) + (sTemp * 0.20) + (sTDS * 0.15);
}

// =========================================================================
// 6. BLUETOOTH MOBILE OUTPUT (Clean Formatted Report Every 20 Seconds)
// =========================================================================
void sendBluetoothReport() {
  String msg = "\n===== POND WATER MONITOR (20s UPDATE) =====\n";
  msg += "Pond Health Score (WQI): " + String(pond.wqi_score, 1) + " %\n";
  msg += "-------------------------------------------\n";
  msg += "[DIRECT SENSORS]\n";
  msg += "1. Dissolved Oxygen : " + String(pond.do_mgL, 2) + " mg/L\n";
  msg += "2. Water Temp       : " + String(pond.temp_C, 2) + " C\n";
  msg += "3. Conductivity (EC): " + String(pond.ec_uScm, 0) + " uS/cm\n";
  msg += "4. Water pH         : " + String(pond.ph, 2) + "\n";
  msg += "[CALCULATED PARAMETERS]\n";
  msg += "5. DO Saturation    : " + String(pond.do_sat_pct, 1) + " %\n";
  msg += "6. TDS              : " + String(pond.tds_ppm, 0) + " ppm\n";
  msg += "7. Salinity         : " + String(pond.salinity_ppt, 2) + " ppt\n";
  msg += "8. Toxic NH3 Frac   : " + String(pond.toxic_nh3_pct, 2) + " %\n";
  msg += "9. Resistivity      : " + String(pond.resistivity_kOhm, 2) + " kOhm-cm\n";
  msg += "10. Water Density   : " + String(pond.density_kgm3, 2) + " kg/m3\n";
  msg += "11. DO Drop Rate    : " + String(pond.do_drop_rate, 2) + " mg/L/hr\n";
  msg += "12. Crash Estimate  : " + (pond.hrs_to_danger > 50 ? "Safe/Stable" : String(pond.hrs_to_danger, 1) + " hrs") + "\n";
  msg += "===========================================\n";

  Serial.print(msg);
  if (SerialBT.hasClient()) {
    SerialBT.print(msg);
  }
}

// =========================================================================
// 7. WI-FI WEB DASHBOARD (Auto-Refreshes Every 20 Seconds on Mobile)
// =========================================================================
void handleRoot() {
  String statusColor = (pond.wqi_score >= 75) ? "#16a34a" : ((pond.wqi_score >= 50) ? "#d97706" : "#dc2626");
  String crashText = (pond.hrs_to_danger > 50) ? "Safe / Stable" : String(pond.hrs_to_danger, 1) + " hrs";

  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<meta http-equiv='refresh' content='20'>";  // Auto-refresh webpage every 20 seconds
  html += "<title>Aquaculture Pond Monitor</title>";
  html += "<style>";
  html += "body{font-family:Arial,sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:15px;}";
  html += "h2{text-align:center;color:#38bdf8;margin-bottom:5px;}";
  html += ".sub{text-align:center;font-size:13px;color:#94a3b8;margin-bottom:15px;}";
  html += ".wqi{background:" + statusColor + ";padding:15px;border-radius:12px;text-align:center;margin-bottom:15px;}";
  html += ".wqi h1{margin:0;font-size:32px;}";
  html += ".grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;}";
  html += ".card{background:#1e293b;padding:12px;border-radius:10px;border-left:4px solid #38bdf8;}";
  html += ".lbl{font-size:12px;color:#94a3b8;}";
  html += ".val{font-size:20px;font-weight:bold;margin-top:4px;color:#ffffff;}";
  html += "</style></head><body>";

  html += "<h2>5-Acre Fish Pond Monitor</h2>";
  html += "<div class='sub'>Live Auto-Update Every 20 Seconds</div>";
  html += "<div class='wqi'><div style='font-size:14px;'>POND HEALTH SCORE (WQI)</div><h1>" + String(pond.wqi_score, 1) + "%</h1></div>";

  html += "<div class='grid'>";
  html += "<div class='card'><div class='lbl'>Dissolved Oxygen</div><div class='val'>" + String(pond.do_mgL, 2) + " mg/L</div></div>";
  html += "<div class='card'><div class='lbl'>DO Saturation</div><div class='val'>" + String(pond.do_sat_pct, 1) + " %</div></div>";
  html += "Water Temperature" + String(pond.temp_C, 2) + " °C";
  html += "Water pH" + String(pond.ph, 2) + "";
  html += "Conductivity (EC)" + String(pond.ec_uScm, 0) + " μS/cm";
  html += "Total Dissolved Solids" + String(pond.tds_ppm, 0) + " ppm";
  html += "Salinity" + String(pond.salinity_ppt, 2) + " ppt";
  html += "Toxic Ammonia (% NH3)" + String(pond.toxic_nh3_pct, 2) + " %";
  html += "Water Resistivity" + String(pond.resistivity_kOhm, 2) + " kΩ·cm";
  html += "Water Density" + String(pond.density_kgm3, 2) + " kg/m³";
  html += "DO Drop Rate" + String(pond.do_drop_rate, 2) + " mg/L/hr";
  html += "Crash Prediction (<3mg/L)" + crashText + "";
  html += "";
  server.send(200, "text/html", html);
}
// =========================================================================
// 8. SETUP & MAIN LOOP
// =========================================================================
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);  // ESP32 I2C: SDA = GPIO 21, SCL = GPIO 22
  tempSensor.begin();
  // Initialize Bluetooth
  SerialBT.begin(BT_DEVICE_NAME);
  Serial.println("Bluetooth Ready: Pair with 'PondMonitor_ESP32'");
  // Initialize ADS1115
  if (!ads.begin()) {
    Serial.println("ERROR: ADS1115 not detected! Check SDA (21) & SCL (22).");
  }
  ads.setGain(GAIN_ONE);  // +/- 4.096V range
  // Connect to Wi-Fi (Also starts a local Hotspot if router is out of range at the pond!)
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("PondMonitor_WiFi", "12345678");  // Direct Pond Hotspot (IP: 192.168.4.1)
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 15) {
    delay(500);
    Serial.print(".");
    retries++;
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Router IP Address: http://");
    Serial.println(WiFi.localIP());
  }
  Serial.print("Pond Hotspot IP:   http://");
  Serial.println(WiFi.softAPIP());
  // Start Web Server
  server.on("/", handleRoot);
  server.begin();
  // Take first reading immediately on boot
  updateAllParameters();
  sendBluetoothReport();
  lastUpdateMs = millis();
  lastHourMs = millis();
}
void loop() {
  server.handleClient();  // Keep web dashboard responsive at all times
  // Update sensors, webpage data, and Bluetooth every 20 seconds
  if (millis() - lastUpdateMs >= UPDATE_INTERVAL_MS) {
    lastUpdateMs = millis();
    updateAllParameters();
    sendBluetoothReport();
  }
}