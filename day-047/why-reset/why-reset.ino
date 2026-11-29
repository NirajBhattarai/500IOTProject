// Why did it reset? Read the reset reason and uptime, and show them.
// Day 47 of 500. Day 34 used esp_reset_reason() for the watchdog case only.
// Today every boot leaves a clue: why we woke, and how long we've been awake.
// The 60 Second Engineer

#include <WiFi.h>
#include <WebServer.h>
#include "esp_system.h"
#include "secrets.h"

const int LED_PIN = 26;      // LED + 220 Ω to GND — heartbeat while alive
const int RESTART_PIN = 33;  // button to GND, INPUT_PULLUP — press = soft restart
const unsigned long BLINK_MS = 400;
const unsigned long DEBOUNCE_MS = 50;   // Day 4
const unsigned long PRINT_MS = 1000;

WebServer server(80);

esp_reset_reason_t bootReason;
String reasonName;
unsigned long lastBlink = 0;
unsigned long lastPrint = 0;
unsigned long lastEdgeMs = 0;
bool ledOn = false;

// Map the enum to a short label the phone can show.
String nameFor(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "POWER ON";
    case ESP_RST_EXT:       return "RESET PIN";
    case ESP_RST_SW:        return "SOFTWARE";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT WDT";
    case ESP_RST_TASK_WDT:  return "TASK WDT";
    case ESP_RST_WDT:       return "OTHER WDT";
    case ESP_RST_DEEPSLEEP: return "DEEP SLEEP";
    case ESP_RST_BROWNOUT:  return "BROWNOUT";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "UNKNOWN";
  }
}

unsigned long uptimeSec() {
  return millis() / 1000UL;
}

String pageHtml() {
  String h = "<!DOCTYPE html><html><head><meta charset=utf-8>"
             "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
             "<title>Black box</title><style>"
             "body{margin:0;background:#0F1729;color:#F1F5F9;font-family:sans-serif;"
             "display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:100vh}"
             "h2{font-size:1.3rem;color:#F59E0B;margin:0.2em 0;letter-spacing:2px}"
             "h1{font-size:2.8rem;color:#22D3EE;margin:0.15em 0;text-align:center}"
             "p{font-size:1.6rem;margin:0.4em 0}small{opacity:0.55}"
             "</style><meta http-equiv=refresh content=1></head><body>"
             "<h2>RESET REASON</h2><h1>";
  h += reasonName;
  h += "</h1><p>Uptime <span style=\"color:#F59E0B\">";
  h += String(uptimeSec());
  h += " s</span></p>"
       "<small>GPIO 33 soft-restarts</small></body></html>";
  return h;
}

void handleRoot() {
  server.send(200, "text/html", pageHtml());
}

void handleData() {
  String json = "{";
  json += "\"reason\":\"" + reasonName + "\",";
  json += "\"code\":" + String((int)bootReason) + ",";
  json += "\"uptime\":" + String(uptimeSec());
  json += "}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(RESTART_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);

  // Real reboot clears RAM. The desktop sim re-runs setup() only, so reset these here.
  lastBlink = 0;
  lastPrint = 0;
  lastEdgeMs = 0;
  ledOn = false;

  // THE IDEA: read why we woke, once, before anything else.
  bootReason = esp_reset_reason();
  reasonName = nameFor(bootReason);

  Serial.print("Reset reason: ");
  Serial.print(reasonName);
  Serial.print(" (code ");
  Serial.print((int)bootReason);
  Serial.println(")");
  Serial.println("Uptime starts at 0 s this boot");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  Serial.print("Wi-Fi: ");
  Serial.println(WIFI_NAME);
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
  }
  Serial.print("Open http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
  Serial.println("Black box page up. Press GPIO 33 to soft-restart.");
}

void loop() {
  unsigned long now = millis();

  if (now - lastBlink >= BLINK_MS) {
    lastBlink = now;
    ledOn = !ledOn;
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  }

  if (now - lastPrint >= PRINT_MS) {
    lastPrint = now;
    Serial.print("Uptime ");
    Serial.print(uptimeSec());
    Serial.print(" s | reason ");
    Serial.println(reasonName);
  }

  server.handleClient();

  // Press = soft restart on purpose so the next boot reason is SOFTWARE.
  if (digitalRead(RESTART_PIN) == LOW) {
    if (now - lastEdgeMs < DEBOUNCE_MS) return;
    lastEdgeMs = now;
    Serial.println("Soft restart — see you with SOFTWARE");
    delay(50);   // let the serial line finish
    esp_restart();
  }
}
