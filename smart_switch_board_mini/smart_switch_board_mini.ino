
#include "wifi_manager.h"

/* ================= SETUP ================= */

void setup() {

  Serial.begin(115200);

  delay(500);

  Serial.println();
  Serial.println("ESP32-C3 HOME AUTOMATION");

  // Initialize relays, buttons and fan PWM.
  initDevices();

  // Connect saved WiFi or start configuration AP.
  initWiFi();
}

/* ================= MAIN LOOP ================= */

void loop() {

  static unsigned long lastDot = 0;
  static bool apIPPrinted = false;
  static bool staIPPrinted = false;

  // WiFi connection status indication.
  if ((WiFi.getMode() & WIFI_STA) &&
      WiFi.status() != WL_CONNECTED) {

    if (millis() - lastDot > 500) {

      lastDot = millis();

      Serial.print(".");
    }
  }

  // AP IP information.
  if ((WiFi.getMode() & WIFI_AP) && !apIPPrinted) {

    Serial.println();
    Serial.println("AP MODE ACTIVE");

    Serial.print("AP IP Address : http://");
    Serial.println(WiFi.softAPIP());

    Serial.println("Open this IP to select WiFi");

    apIPPrinted = true;
  }

  // STA IP information.
  if (WiFi.status() == WL_CONNECTED && !staIPPrinted) {

    Serial.println();
    Serial.println("WiFi Connected");

    Serial.print("Device Control Page : http://");
    Serial.println(WiFi.localIP());

    staIPPrinted = true;
  }

  // Run the active web server.
  server.handleClient();

  // Scan physical buttons continuously.
  handleButtons();

  delay(1);
}
