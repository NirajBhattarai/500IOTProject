// Wi-Fi Doorbell: a push button rings a piezo and your phone counts the rings.
// Day 4 of 500. Day 3 made a decision from a sensor. Today the input is a button, and buttons lie.
// The 60 Second Engineer

#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"

const int BUTTON_PIN = 33;  // GPIO 33: safe input pin, no boot-strapping job. Button goes to GND.
const int BUZZER_PIN = 25;  // GPIO 25: the same passive piezo as Day 3

// The new idea. The pin must sit still this long before we believe it.
const unsigned long WAIT_MS = 50;

WebServer server(80);

int lastLevel = HIGH;        // what the pin said last pass (HIGH = not pressed, thanks to the pull-up)
int state = HIGH;            // what we have decided the button is doing
uint32_t changedAt = 0;      // when the pin last changed, in ms
int rings = 0;
uint32_t lastRingMs = 0;

void ring() {
  rings++;
  lastRingMs = millis();
  tone(BUZZER_PIN, 1319, 250);   // a short "ding". With a duration, tone() does not block.
  Serial.print("Ding! Ring number ");
  Serial.println(rings);
}

// Debounce. Metal contacts bounce for a few ms when pressed, so the pin
// flickers HIGH/LOW. Every change restarts the wait; only a level that
// has held still for WAIT_MS counts. Then ring on the press, not the release.
void checkButton() {
  int level = digitalRead(BUTTON_PIN);
  if (level != lastLevel) {
    lastLevel = level;
    changedAt = millis();
  }
  uint32_t quiet = millis() - changedAt;
  if (quiet < WAIT_MS) return;
  if (level == state) return;
  state = level;
  if (state == LOW) ring();
}

void showPage() {
  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                "<meta http-equiv='refresh' content='2'>"
                "<title>Doorbell</title><style>"
                "body{background:#0F1729;color:#F1F5F9;font-family:sans-serif;text-align:center;padding-top:10vh}"
                "h1{font-size:6em;margin:.05em 0;color:#F59E0B}"
                "h2{font-size:1.2em;letter-spacing:.2em;color:#22D3EE}"
                "p{font-size:1.3em}"
                "small{opacity:.6}"
                "</style></head><body>";
  html += "<h2>DOORBELL</h2><h1>";
  html += String(rings);
  html += "</h1><p>";
  html += rings == 1 ? "ring" : "rings";
  if (rings > 0) {
    html += "<br>last one ";
    html += String((millis() - lastRingMs) / 1000);
    html += " s ago";
  }
  html += "</p><small>Refreshes every 2 seconds</small></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // reads HIGH until the button connects it to GND
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.println();
  Serial.println("Wi-Fi Doorbell, Day 4. Debounce 50 ms.");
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
  Serial.println("Web server started. Press the button.");
}

void loop() {
  server.handleClient();
  checkButton();
}
