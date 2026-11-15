// Tap or Hold: one button, two jobs. A tap rings the doorbell, a hold resets the count.
// Day 5 of 500. Day 4 made one press count once (debounce). Today we time how long that clean press lasts.
// The 60 Second Engineer

#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"

const int BUTTON_PIN = 33;  // same wiring as Day 4: button from GPIO 33 to GND
const int BUZZER_PIN = 25;  // the passive piezo from Day 3

const unsigned long WAIT_MS = 50;    // debounce, from Day 4
const unsigned long HOLD_MS = 1000;  // the new idea: held this long counts as a hold

WebServer server(80);

int lastLevel = HIGH;      // raw pin last pass (HIGH = up, thanks to the pull-up)
int state = HIGH;          // the clean, debounced button state
uint32_t changedAt = 0;    // when the raw pin last moved
uint32_t pressedAt = 0;    // when the clean press began: the stopwatch
bool held = false;         // has this press already fired as a hold?
int rings = 0;
String lastJob = "none yet";

void tap(uint32_t ms) {
  rings++;
  lastJob = "tap, ring";
  tone(BUZZER_PIN, 1319, 150);    // short, high ding
  Serial.print("Tap, held ");
  Serial.print(ms);
  Serial.print(" ms. Ring number ");
  Serial.println(rings);
}

void hold() {
  rings = 0;
  lastJob = "hold, reset";
  tone(BUZZER_PIN, 440, 600);     // long, low tone: clearly a different job
  Serial.println("Hold, 1 s reached. Count reset to 0");
}

void checkButton() {
  int level = digitalRead(BUTTON_PIN);
  if (level != lastLevel) {
    lastLevel = level;
    changedAt = millis();
  }
  if (millis() - changedAt < WAIT_MS) return;
  if (level != state) {
    state = level;
    if (state == LOW) {
      pressedAt = millis();
      held = false;
    } else if (!held) {
      tap(millis() - pressedAt);
    }
  }
  if (state == LOW && !held &&
      millis() - pressedAt >= HOLD_MS) {
    held = true;
    hold();
  }
}

void showPage() {
  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                "<meta http-equiv='refresh' content='2'>"
                "<title>Doorbell</title><style>"
                "body{background:#0F1729;color:#F1F5F9;font-family:sans-serif;text-align:center;padding-top:10vh}"
                "h1{font-size:6em;margin:.05em 0;color:#22D3EE}"
                "h2{font-size:1.2em;letter-spacing:.2em}"
                "p{font-size:1.3em}"
                ".job{color:#F59E0B}"
                "</style></head><body>";
  html += "<h2>DOORBELL</h2><h1>";
  html += String(rings);
  html += "</h1><p>";
  html += rings == 1 ? "ring" : "rings";
  html += "</p><p class='job'>last: ";
  html += lastJob;
  html += "</p><small>Tap to ring. Hold 1 s to reset.</small></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // HIGH until the button connects it to GND
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.println();
  Serial.println("Tap or Hold, Day 5. Tap to ring, hold 1 s to reset.");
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
  Serial.println("Web server started. Tap or hold the button.");
}

void loop() {
  server.handleClient();
  checkButton();
}
