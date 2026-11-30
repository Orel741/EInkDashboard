#pragma once
#include <stddef.h>
#include "model.h"

// Departures come from the public IDOS departure board for IDS JMK:
//   https://idos.cz/idsjmk/odjezdy/vysledky/?f=<stop name>
// The page embeds about 32 upcoming departures as JSON (line, platform,
// destination, scheduled time, live delay). We scan the page text for those
// fields instead of parsing HTML, so a layout change around them is harmless.

// Builds the IDOS URL path+query for a stop name (UTF-8, percent-encoded).
void idosPath(const char* stop, char* out, size_t outSize);

// Fills `out` from the page text. Keeps departures matching cfg.platform and
// cfg.lines that leave at or after `now`, sorted by real departure time.
// Returns the number kept.
int parseIdos(const char* page, size_t len, const BoardConfig& cfg, time_t now, Board& out);

// Exposed for tests: "2026-11-30T20:12:00+01:00" -> UTC epoch (0 on error).
time_t parseIsoTime(const char* s);
