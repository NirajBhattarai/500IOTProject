// Heat Alert: an ESP32 reads a DHT22, decides, and sounds a piezo buzzer.
// Day 3 of 500. Day 1 switched an output, Day 2 read an input. Today a rule sits between them.
// The 60 Second Engineer

#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"         // Library Manager: "DHT sensor library" by Adafruit
                         // Also install: "Adafruit Unified Sensor" by Adafruit
#include "secrets.h"

const int DHT_PIN = 27;     // GPIO 27: safe digital pin, no boot-strapping job (same as Day 2)
const int BUZZER_PIN = 25;  // GPIO 25: safe output pin. A small passive piezo draws a few mA.
#define DHT_TYPE DHT22      // Use DHT11 if that is what your kit has

// The rule. Two numbers, not one: that gap is what stops the buzzer chattering.
const float ALERT_ON_C = 26.0;    // at or above this, alert
const float ALERT_OFF_C = 25.5;   // at or below this, clear
const unsigned int BEEP_HZ = 2000;
const unsigned long BEEP_MS = 120;
const unsigned long BEEP_EVERY_MS = 1500;

DHT dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

float lastTemp = NAN;     // last good Celsius reading (NAN until the first success)
float lastHum = NAN;
bool alerting = false;
unsigned long lastReadMs = 0;
unsigned long lastBeepMs = 0;

// The DHT22 is slow: about 2 seconds between reads. Cache so page requests stay fast.
void refreshReading() {
  if (millis() - lastReadMs < 2000 && !isnan(lastTemp)) return;
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  lastReadMs = millis();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT read failed. Check 3.3 V, GND and DATA on GPIO 27.");
    return;
  }
  lastTemp = t;
  lastHum = h;
  Serial.print("Temp ");
  Serial.print(lastTemp, 1);
  Serial.print(" C  Humidity ");
  Serial.print(lastHum, 0);
  Serial.print(" %  ");
  Serial.println(alerting ? "ALERT" : "normal");
}

// The new idea: turn a number into a decision. The gap between the two
// thresholds is hysteresis, so a reading wobbling at 26.0 cannot flip
// the alert on and off every second.
void updateAlert() {
  if (isnan(lastTemp)) return;
  if (!alerting && lastTemp >= ALERT_ON_C) {
    alerting = true;
    lastBeepMs = 0;  // beep on the next pass through loop()
    Serial.print("ALERT ON: ");
    Serial.print(lastTemp, 1);
    Serial.println(" C reached the 26.0 C limit.");
  } else if (alerting && lastTemp <= ALERT_OFF_C) {
    alerting = false;
    noTone(BUZZER_PIN);
    Serial.print("Alert cleared: ");
    Serial.println(lastTemp, 1);
  }
}

void showPage() {
  refreshReading();
  String state = isnan(lastTemp) ? "WAITING" : (alerting ? "ALERT" : "NORMAL");
  String colour = alerting ? "#F59E0B" : "#22D3EE";
  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                "<meta http-equiv='refresh' content='2'>"
                "<title>Heat Alert</title><style>"
                "body{background:#0F1729;color:#F1F5F9;font-family:sans-serif;text-align:center;padding-top:10vh}"
                "h1{font-size:5em;margin:.05em 0;color:" + colour + "}"
                "h2{font-size:1.2em;letter-spacing:.2em;color:" + colour + "}"
                "p{font-size:1.3em;color:#F1F5F9}"
                "small{opacity:.6}"
                "</style></head><body>";
  html += "<h2>" + state + "</h2>";
  if (isnan(lastTemp)) {
    html += "<h1>--</h1><p>Waiting for sensor</p>";
  } else {
    html += "<h1>";
    html += String(lastTemp, 1);
    html += "&deg;C</h1><p>";
    html += String(lastHum, 0);
    html += "% humidity</p>";
  }
  html += "<p>Alert at 26.0 &deg;C<br>Clears at 25.5 &deg;C</p>";
  html += "<small>Refreshes every 2 seconds</small></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  dht.begin();

  Serial.println();
  Serial.println("Heat Alert, Day 3. Alert at 26.0 C, clear at 25.5 C.");
  Serial.print("Joining Wi-Fi: ");
  Serial.println(WIFI_NAME);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  int seconds = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    if (++seconds % 20 == 0) {
      Serial.println();
      Serial.println("Still trying. Check secrets.h, and use a 2.4 GHz network.");
    }
  }

  Serial.println();
  Serial.print("Connected. Open this on your phone: http://");
  Serial.println(WiFi.localIP());

  server.on("/", showPage);
  server.begin();
  Serial.println("Web server started. Waiting for requests.");
}

void loop() {
  server.handleClient();
  refreshReading();
  updateAlert();
  // One short beep every 1.5 s while alerting. tone() with a duration does not block.
  if (alerting && millis() - lastBeepMs >= BEEP_EVERY_MS) {
    lastBeepMs = millis();
    tone(BUZZER_PIN, BEEP_HZ, BEEP_MS);
  }
}
