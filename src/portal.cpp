#include "portal.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "settings.h"
#include "portal_html.h"
#include "net.h"

static const size_t JSON_SIZE = 3072;

bool loadSettings(Settings& s) {
  settingsDefaults(s);
  Preferences p;
  p.begin("eink", true);
  String json = p.getString("cfg", "");
  p.end();
  if (json.isEmpty()) return false;
  return settingsFromJson(json.c_str(), s);
}

void saveSettings(const Settings& s) {
  char* json = (char*)malloc(JSON_SIZE);
  if (!json) return;
  settingsToJson(s, json, JSON_SIZE, true);
  Preferences p;
  p.begin("eink", false);
  p.putString("cfg", json);
  p.end();
  free(json);
}

// Platforms and lines of a stop, from the IDS JMK departures API.
// Only used to help fill in the form; the dashboard itself reads IDOS.
static String lookupStop(const String& name) {
  if (WiFi.status() != WL_CONNECTED) {
    return "{\"error\":\"Zařízení není připojené k internetu. Nejdřív ulož Wi-Fi, pak se sem vrať.\"}";
  }
  String path = "/api/departures/busstop-by-name?busStopName=";
  for (size_t i = 0; i < name.length(); i++) {
    uint8_t c = name[i];
    if (isalnum(c)) path += (char)c;
    else { char b[4]; snprintf(b, sizeof(b), "%%%02X", c); path += b; }
  }
  char* body = nullptr;
  long len = httpsGet("www.idsjmk.cz", path.c_str(), &body, 64 * 1024);
  if (len <= 0) return "{\"error\":\"Hledání selhalo.\"}";
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body, len);
  free(body);
  if (err) return "{\"error\":\"Neočekávaná odpověď IDS JMK.\"}";

  JsonDocument out;
  JsonArray arr = out.to<JsonArray>();
  for (JsonObject st : doc["stops"].as<JsonArray>()) {
    JsonObject o = arr.add<JsonObject>();
    o["name"] = st["stop"]["fullName"];
    JsonArray signs = o["signs"].to<JsonArray>();
    for (JsonObject sg : st["signs"].as<JsonArray>()) {
      JsonObject so = signs.add<JsonObject>();
      so["number"] = sg["busStopSign"]["number"];
      so["description"] = sg["busStopSign"]["description"];
      JsonArray lines = so["lines"].to<JsonArray>();
      for (JsonObject d : sg["departures"].as<JsonArray>()) {
        const char* l = d["link"] | "";
        bool seen = false;
        for (JsonVariant v : lines) if (strcmp(v.as<const char*>(), l) == 0) seen = true;
        if (!seen) lines.add(l);
      }
    }
  }
  String s;
  serializeJson(out, s);
  return s;
}

void runPortal(Settings& s, unsigned long timeoutMs) {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(PORTAL_SSID);
  if (s.wifiSsid[0]) WiFi.begin(s.wifiSsid, s.wifiPass);  // lets "Najít" reach the internet
  IPAddress ip = WiFi.softAPIP();
  DNSServer dns;
  dns.start(53, "*", ip);  // every name resolves to us -> phones open the page by themselves
  WebServer server(80);
  unsigned long lastRequest = millis();
  bool restart = false;

  server.on("/", HTTP_GET, [&]() {
    lastRequest = millis();
    server.send_P(200, "text/html; charset=utf-8", PORTAL_HTML);
  });
  server.on("/api/settings", HTTP_GET, [&]() {
    lastRequest = millis();
    char* json = (char*)malloc(JSON_SIZE);
    settingsToJson(s, json, JSON_SIZE, false);
    server.send(200, "application/json", json);
    free(json);
  });
  server.on("/api/settings", HTTP_POST, [&]() {
    lastRequest = millis();
    if (!settingsFromJson(server.arg("plain").c_str(), s)) {
      server.send(400, "text/plain", "bad json");
      return;
    }
    saveSettings(s);
    server.send(200, "application/json", "{\"ok\":true}");
    restart = true;
  });
  server.on("/api/scan", HTTP_GET, [&]() {
    lastRequest = millis();
    int n = WiFi.scanNetworks();
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < n; i++) {
      String ssid = WiFi.SSID(i);
      bool seen = false;
      for (JsonVariant v : arr) if (ssid == v.as<const char*>()) seen = true;
      if (!seen && ssid.length()) arr.add(ssid);
    }
    String out;
    serializeJson(doc, out);
    server.send(200, "application/json", out);
  });
  server.on("/api/lookup", HTTP_GET, [&]() {
    lastRequest = millis();
    server.send(200, "application/json", lookupStop(server.arg("stop")));
  });
  server.onNotFound([&]() {  // captive portal checks from phones land here
    server.sendHeader("Location", String("http://") + ip.toString() + "/", true);
    server.send(302, "text/plain", "");
  });
  server.begin();
  Serial.printf("Portal up: join %s, open http://%s/\n", PORTAL_SSID, ip.toString().c_str());

  while (millis() - lastRequest < timeoutMs) {
    dns.processNextRequest();
    server.handleClient();
    if (restart) {
      delay(1500);  // let the response reach the phone
      ESP.restart();
    }
    delay(2);
  }
  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
}
