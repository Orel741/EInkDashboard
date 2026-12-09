// Czech name days ("Svátek má …").
#pragma once

// Name(s) celebrating on a date, e.g. "Václav a Václava". Days without a name
// (holidays such as Nový rok) start with '*'. nullptr when there is nothing.
const char* namedayFor(int month, int day);  // month 1–12, day 1–31
