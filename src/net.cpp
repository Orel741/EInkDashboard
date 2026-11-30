#include "net.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

long httpsGet(const char* host, const char* path, char** out, size_t maxLen) {
  *out = nullptr;
  WiFiClientSecure client;
  // The data is public and read-only, so the certificate is not pinned.
  client.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);  // no chunked encoding: the body can be read as one stream
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  http.setUserAgent("Mozilla/5.0 (compatible; EInkDashboard/1.0)");
  String url = String("https://") + host + path;
  if (!http.begin(client, url)) return -1;
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("GET %s -> %d\n", url.c_str(), code);
    http.end();
    return -1;
  }

  char* buf = (char*)ps_malloc(maxLen + 1);
  if (!buf) buf = (char*)malloc(maxLen + 1);
  if (!buf) { http.end(); return -1; }

  WiFiClient* stream = http.getStreamPtr();
  int expected = http.getSize();  // -1 when unknown
  size_t len = 0;
  unsigned long last = millis();
  while (len < maxLen && (expected < 0 || (int)len < expected)) {
    int avail = stream->available();
    if (avail > 0) {
      size_t want = min((size_t)avail, maxLen - len);
      int n = stream->readBytes(buf + len, want);
      if (n > 0) { len += n; last = millis(); }
    } else if (!stream->connected()) {
      break;
    } else if (millis() - last > 15000) {
      break;  // stalled
    } else {
      delay(5);
    }
  }
  buf[len] = '\0';
  http.end();
  Serial.printf("GET %s -> %u bytes\n", url.c_str(), (unsigned)len);
  *out = buf;
  return (long)len;
}
