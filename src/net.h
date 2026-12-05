// HTTPS downloads on the ESP32 (device only).
#pragma once
#include <stddef.h>

// Downloads https://host/path into a buffer allocated in PSRAM (null-terminated).
// Returns the length, or -1 on failure. The caller frees the buffer with free().
long httpsGet(const char* host, const char* path, char** out, size_t maxLen);
