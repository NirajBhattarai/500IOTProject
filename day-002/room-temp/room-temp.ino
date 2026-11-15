// Room Temp: an ESP32 reads a DHT22 and serves the live reading to your phone.
// Day 2 of 500. Builds on Day 1's web server — now the board senses, not just switches.
// The 60 Second Engineer

#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"         // Library Manager: "DHT sensor library" by Adafruit
                         // Also install: "Adafruit Unified Sensor" by Adafruit
#include "secrets.h"

const int DHT_PIN = 27;  // GPIO 27: safe digital pin, no boot-strapping job
#define DHT_TYPE DHT22   // Use DHT11 if that is what your kit has

DHT dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

float lastTemp = NAN;    // last good Celsius reading (NAN until the first success)
float lastHum = NAN;
unsigned long lastReadMs = 0;

// DHT22 needs about 2 seconds between reads. Cache so the page stays fast.
void refreshReading() {
  if (millis() - lastReadMs < 2000 && !isnan(lastTemp)) return;
  float t = dht.readTemperature();  // Celsius
  float h = dht.readHumidity();
  lastReadMs = millis();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT read failed. Check wiring and the 3.3 V / GND / DATA pins.");
    return;
  }
  lastTemp = t;
  lastHum = h;
  Serial.print("Temp ");
  Serial.print(lastTemp, 1);
  Serial.print(" C  Humidity ");
  Serial.print(lastHum, 0);
  Serial.println(" %");
}

void showPage() {
  refreshReading();
  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                "<meta http-equiv='refresh' content='3'>"
                "<title>Room Temp</title><style>"
                "body{background:#0F1729;color:#F1F5F9;font-family:sans-serif;text-align:center;padding-top:12vh}"
                "h1{font-size:5em;margin:.1em 0;color:#22D3EE}"
                "p{font-size:1.4em;color:#F59E0B}"
                "small{opacity:.55}"
                "</style></head><body>";
  if (isnan(lastTemp)) {
    html += "<h1>--</h1><p>Waiting for sensor</p>";
  } else {
    html += "<h1>";
    html += String(lastTemp, 1);
    html += "&deg;C</h1><p>";
    html += String(lastHum, 0);
    html += "% humidity</p>";
  }
  html += "<small>Refreshes every 3 seconds</small></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  Serial.println();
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
      Serial.println("Still trying. Check the name and password in secrets.h,");
      Serial.println("and that the network is 2.4 GHz (an ESP32 cannot see 5 GHz).");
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
}
