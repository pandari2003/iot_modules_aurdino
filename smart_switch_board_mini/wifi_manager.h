
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "device_controle.h"

#define AP_NAME "ESP-Setup"
#define AP_PASS "123456789"
#define WIFI_TIMEOUT 15000

// The single web server is shared by AP configuration and device control.
WebServer server(80);
Preferences prefs;

bool configServerStarted = false;
bool deviceServerStarted = false;

String savedSSID;
String savedPASS;

/* ================= FUNCTION DECLARATIONS ================= */

void handleConfig();
void handleSave();
void handleNotFound();
String wifiPage();

/* ================= CONFIGURATION SERVER ================= */

void startConfigServer() {

  if (configServerStarted) return;

  server.stop();
  delay(100);

  server.on("/", HTTP_GET, handleConfig);
  server.on("/save", HTTP_GET, handleSave);
  server.onNotFound(handleNotFound);

  server.begin();

  configServerStarted = true;
  deviceServerStarted = false;

  Serial.println("Configuration Web Server Started");
}

/* ================= WIFI PAGE ================= */

String wifiPage() {

  String page =
    "<!DOCTYPE html><html><head>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "</head><body style='text-align:center;font-family:Arial;'>"
    "<h2>Select WiFi</h2>"
    "<form action='/save'>"
    "<select name='ssid'>";

  WiFi.scanDelete();

  int n = WiFi.scanNetworks(false, true);

  for (int i = 0; i < n; i++) {

    String ssid = WiFi.SSID(i);

    page += "<option value='" + ssid + "'>" + ssid + "</option>";
  }

  page +=
    "</select><br><br>"
    "<input type='password' name='pass' placeholder='Password'>"
    "<br><br>"
    "<input type='submit' value='Connect'>"
    "</form></body></html>";

  return page;
}

/* ================= CONFIG PAGE HANDLER ================= */

void handleConfig() {

  server.send(200, "text/html", wifiPage());
}

/* ================= SAVE WIFI CREDENTIALS ================= */

void handleSave() {

  String ssid = server.arg("ssid");
  String pass = server.arg("pass");

  if (ssid.length() == 0) {
    server.send(400, "text/plain", "Please select a WiFi network");
    return;
  }

  prefs.begin("wifi", false);

  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);

  prefs.end();

  WiFi.disconnect();
  delay(300);

  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);

  WiFi.begin(ssid.c_str(), pass.c_str());

  Serial.print("Connecting to WiFi");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < WIFI_TIMEOUT) {

    handleButtons();

    Serial.print(".");
    delay(50);
  }

  if (WiFi.status() == WL_CONNECTED) {

    String ip = WiFi.localIP().toString();

    String page =
      "<html><body style='text-align:center;font-family:Arial;'>"
      "<h2>WiFi Connected</h2>"
      "<p>Device Control Page:</p>"
      "<h3>http://" + ip + "</h3>"
      "<br><br>"
      "<a href='http://" + ip + "'>"
      "<button style='padding:10px 20px;font-size:16px;'>"
      "Open Control Page</button>"
      "</a>"
      "</body></html>";

    server.send(200, "text/html", page);

    server.client().stop();

    delay(1000);

    ESP.restart();
  }
  else {

    server.send(200, "text/html",
      "<h3>WiFi Connection Failed. Restart ESP32 and configure again.</h3>");

    server.client().stop();

    delay(1000);

    ESP.restart();
  }
}

/* ================= NOT FOUND ================= */

void handleNotFound() {

  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

/* ================= AP MODE ================= */

void startAP() {

  WiFi.disconnect();
  delay(300);

  WiFi.mode(WIFI_AP);

  delay(300);

  WiFi.softAP(AP_NAME, AP_PASS);

  delay(300);

  Serial.println();
  Serial.println("===== AP MODE =====");

  Serial.print("SSID : ");
  Serial.println(AP_NAME);

  Serial.print("IP   : ");
  Serial.println(WiFi.softAPIP());

  configServerStarted = false;

  startConfigServer();
}

/* ================= CONNECT WIFI ================= */

bool connectWiFi() {

  if (savedSSID == "") {
    return false;
  }

  WiFi.mode(WIFI_AP_STA);

  delay(200);

  WiFi.softAP(AP_NAME, AP_PASS);

  delay(200);

  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);

  WiFi.begin(savedSSID.c_str(), savedPASS.c_str());

  Serial.print("Connecting");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED) {

    // Continue physical button scanning while connecting.
    handleButtons();

    if (millis() - start >= WIFI_TIMEOUT) {

      Serial.println("\nWiFi Failed");

      WiFi.disconnect();
      delay(100);

      WiFi.mode(WIFI_AP);

      delay(100);

      WiFi.softAP(AP_NAME, AP_PASS);

      configServerStarted = false;

      startConfigServer();

      return false;
    }

    Serial.print(".");
    delay(20);
  }

  Serial.println();
  Serial.println("===== WIFI CONNECTED =====");

  Serial.print("STA IP : ");
  Serial.println(WiFi.localIP());

  Serial.print("AP IP  : ");
  Serial.println(WiFi.softAPIP());

  // Switch the shared web server from configuration
  // routes to the device-control routes.
  configServerStarted = false;

  startDeviceServer();

  deviceServerStarted = true;

  Serial.println("Device Control Server Started");

  return true;
}

/* ================= INIT WIFI ================= */

void initWiFi() {

  prefs.begin("wifi", true);

  savedSSID = prefs.getString("ssid", "");
  savedPASS = prefs.getString("pass", "");

  prefs.end();

  if (!connectWiFi()) {
    startAP();
  }
}

#endif
