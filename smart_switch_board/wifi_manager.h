#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "device_controle.h"

#define AP_NAME "ESP-Setup"
#define AP_PASS "12345678"
#define WIFI_TIMEOUT 15000

WebServer server(80);
Preferences prefs;
bool serverStarted = false;

void handleConfig();
void handleSave();
void handleNotFound();

String savedSSID, savedPASS;

// configuration

void startConfigServer()
{
    server.stop();
    delay(200);

    serverStarted = false;

    server.on("/", handleConfig);
    server.on("/save", handleSave);
    server.onNotFound(handleNotFound);

    server.begin();

    serverStarted = true;
}

/************ WIFI PAGE ************/
String wifiPage() {                                  //ap mode wifi set up page for select available wifies
  String page =
    "<html><body style='text-align:center;'>"
    "<h2>Select WiFi</h2>"
    "<form action='/save'>"
    "<select name='ssid'>";

  WiFi.scanDelete();
  int n = WiFi.scanNetworks(false, true);

  for (int i = 0; i < n; i++) {
    page += "<option value='" + WiFi.SSID(i) + "'>" + WiFi.SSID(i) + "</option>";
  }

  page +=
    "</select><br><br>"             //pasword place holder for wifi setup page in ap mode
    "<input type='password' name='pass' placeholder='Password'><br><br>"
    "<input type='submit' value='Connect'>"
    "</form></body></html>";

  return page;
}

void handleConfig() {
  server.send(200, "text/html", wifiPage());
}

void handleSave() {

  String ssid = server.arg("ssid");
  String pass = server.arg("pass");

  prefs.begin("wifi", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();

  WiFi.disconnect();
  delay(300);

  WiFi.mode(WIFI_AP_STA);

  WiFi.begin(ssid.c_str(), pass.c_str());

  Serial.print("Connecting to WiFi");

  int timeout = 0;

  while (WiFi.status() != WL_CONNECTED && timeout < 20) {
    delay(500);
    Serial.print(".");
    timeout++;
  }

  if (WiFi.status() == WL_CONNECTED) {

    String ip = WiFi.localIP().toString();

    String page =                 //ofter saving wifi credentials show ip addres of device page that ip is local ip address
      "<html><body style='text-align:center;font-family:Arial;'>"
      "<h2>WiFi Connected</h2>"
      "<p>Device Control Page:</p>"
      "<h3>http://" + ip + "</h3>"
      "<br><br>"
      "<a href='http://" + ip + "'>"
      "<button style='padding:10px 20px;font-size:16px;'>Open Control Page</button>"
      "</a>"
      "</body></html>";

    server.send(200, "text/html", page);

    server.client().stop();
    delay(1000);
    ESP.restart();
  }
  else {

    server.send(200, "text/html",
    "<h3>WiFi Connection Failed. Restart ESP32.</h3>");
    
    server.client().stop();
    delay(1000);
    ESP.restart();
}
}

void handleNotFound() {
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

/************ AP MODE ********/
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

  startConfigServer();
}

/******************** CONNECT WIFI ************/
bool connectWiFi() {

  if (savedSSID == "")
    return false;

  WiFi.mode(WIFI_AP_STA);

  delay(200);

  WiFi.softAP(AP_NAME, AP_PASS);

  delay(200);

  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  WiFi.begin(savedSSID.c_str(), savedPASS.c_str());

  Serial.print("Connecting");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED) {

    server.handleClient();
    
    if (millis() - start > WIFI_TIMEOUT) {

      Serial.println("\nWiFi Failed");

      // Keep only AP mode
      WiFi.disconnect();
      delay(300);

      WiFi.mode(WIFI_AP);

      delay(300);

      WiFi.softAP(AP_NAME, AP_PASS);

      delay(300);

      startConfigServer();

      return false;
    }

    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.println("===== WIFI CONNECTED =====");
  Serial.print("STA IP : ");
  Serial.println(WiFi.localIP());

  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  Serial.print("AP IP  : ");
  Serial.println(WiFi.softAPIP());

  // Start the device control server
  startDeviceServer();

  Serial.println("Device Server Started");

  return true;
}
/************************ INIT WIFI ************/
void initWiFi() {

  prefs.begin("wifi", true);

  savedSSID = prefs.getString("ssid", "");
  savedPASS = prefs.getString("pass", "");

  prefs.end();

  if (!connectWiFi()) {
    startAP();
  }
}