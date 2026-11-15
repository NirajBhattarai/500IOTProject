// Phone Light: an ESP32 serves a web page with one button that switches an LED.
// The 60 Second Engineer

#include <WiFi.h>        // joins your Wi-Fi (comes with the ESP32 board package)
#include <WebServer.h>   // answers web requests (also comes with the board package)
#include "secrets.h"     // your Wi-Fi name and password live there, not here

const int LED_PIN = 26;  // GPIO 26: a plain pin with no special job at boot

WebServer server(80);    // 80 is the port browsers knock on by default
bool ledOn = false;      // the board's memory of what the light is doing

// Runs when a browser asks for "/" (the home page).
void showPage() {
  // The page is rebuilt on every visit so it always shows the real LED state.
  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                "<title>Phone Light</title><style>"
                "body{background:#0F1729;color:#F1F5F9;font-family:sans-serif;text-align:center;padding-top:20vh}"
                "a{display:inline-block;padding:1em 2em;border-radius:1em;font-size:2em;font-weight:bold;"
                "text-decoration:none;color:#0F1729;background:";
  html += ledOn ? "#F59E0B" : "#22D3EE";
  html += "}</style></head><body><h1>The light is ";
  html += ledOn ? "ON" : "OFF";
  html += "</h1><a href='/toggle'>";
  html += ledOn ? "Turn off" : "Turn on";
  html += "</a></body></html>";
  server.send(200, "text/html", html);  // 200 means "OK, here is your page"
}

// Runs when a browser asks for "/toggle" (what the button links to).
void toggle() {
  ledOn = !ledOn;
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  Serial.println(ledOn ? "Request: /toggle -> LED ON" : "Request: /toggle -> LED OFF");

  // Send the browser straight back to "/". Without this, the address bar would
  // stay on /toggle and refreshing the page would flip the light again.
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");   // 303 means "go look over there"
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);           // start in a known state: off

  Serial.println();
  Serial.print("Joining Wi-Fi: ");
  Serial.println(WIFI_NAME);
  WiFi.mode(WIFI_STA);                  // station mode: join a network, don't create one
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  int seconds = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    if (++seconds % 20 == 0) {
      // Still waiting: tell the learner the two usual reasons.
      Serial.println();
      Serial.println("Still trying. Check the name and password in secrets.h,");
      Serial.println("and that the network is 2.4 GHz (an ESP32 cannot see 5 GHz).");
    }
  }

  Serial.println();
  Serial.print("Connected. Open this on your phone: http://");
  Serial.println(WiFi.localIP());

  // The menu: which function answers which address.
  server.on("/", showPage);
  server.on("/toggle", toggle);
  server.begin();
  Serial.println("Web server started. Waiting for requests.");
}

void loop() {
  // Check whether a browser is asking for something, and if so, answer it.
  // Nothing gets answered unless this line keeps running.
  server.handleClient();
}
