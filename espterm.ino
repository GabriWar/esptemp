#include "DHTesp.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include "esp_mac.h"

#define DHTPIN      4
#define READ_EVERY  2000

DHTesp     dht;
WebServer  server(80);
DNSServer  dns;

static float   s_temp = 0;
static float   s_hum  = 0;
static bool    s_ok   = false;
static uint32_t s_last = 0;

static const char HTML_HEAD[] PROGMEM =
  "<!DOCTYPE html><html><head>"
  "<meta charset=UTF-8>"
  "<meta http-equiv=refresh content=5>"
  "<meta name=viewport content='width=device-width,initial-scale=1'>"
  "<title>MTZ Sensor</title>"
  "<style>"
  "body{font-family:sans-serif;display:flex;justify-content:center;align-items:center;"
       "height:100vh;margin:0;background:#0f0f1a;color:#eee}"
  ".card{background:#16213e;border-radius:20px;padding:48px 72px;text-align:center;"
         "box-shadow:0 8px 32px rgba(0,0,0,.5)}"
  "h1{margin:0 0 32px;font-size:1.1rem;letter-spacing:.15em;text-transform:uppercase;color:#4a5568}"
  ".row{margin-bottom:28px}"
  ".val{font-size:3.5rem;font-weight:700;line-height:1}"
  ".unit{font-size:1.5rem;color:#90cdf4}"
  ".lbl{font-size:.8rem;letter-spacing:.1em;text-transform:uppercase;color:#4a5568;margin-top:6px}"
  ".temp .val{color:#fc8181}"
  ".hum  .val{color:#63b3ed}"
  "</style></head><body><div class=card>"
  "<h1>MTZ Sensor</h1>";

static const char HTML_TAIL[] PROGMEM =
  "</div></body></html>";

void handleRoot() {
  char buf[128];

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, F("text/html"), "");
  server.sendContent_P(HTML_HEAD);

  if (s_ok) {
    snprintf(buf, sizeof(buf),
      "<div class='row temp'><div class=val>%.1f<span class=unit>&deg;C</span></div>"
      "<div class=lbl>Temperatura</div></div>"
      "<div class='row hum'><div class=val>%.1f<span class=unit>%%</span></div>"
      "<div class=lbl>Umidade</div></div>",
      s_temp, s_hum);
  } else {
    snprintf(buf, sizeof(buf),
      "<div class=row><div class=val style=color:#fc8181>--</div>"
      "<div class=lbl>Sensor offline</div></div>");
  }

  server.sendContent(buf);
  server.sendContent_P(HTML_TAIL);
  server.sendContent("");
}

void setup() {
  Serial.begin(115200);
  delay(3000);
  dht.setup(DHTPIN, DHTesp::DHT11);

  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char ssid[24];
  snprintf(ssid, sizeof(ssid), "mtzsensor%02X%02X", mac[4], mac[5]);

  WiFi.softAP(ssid, "mtz1234567");

  Serial.printf("AP: %s\nIP: %s\n", ssid, WiFi.softAPIP().toString().c_str());

  dns.start(53, "*", WiFi.softAPIP());

  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  uint32_t now = millis();
  if (now - s_last >= READ_EVERY) {
    s_last = now;
    TempAndHumidity d = dht.getTempAndHumidity();
    s_ok   = dht.getStatus() == 0;
    s_temp = d.temperature;
    s_hum  = d.humidity;
  }
  dns.processNextRequest();
  server.handleClient();
}
