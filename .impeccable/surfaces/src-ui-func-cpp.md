---
version: 1
slug: "src-ui-func-cpp"
primary_target: "src/ui_func.cpp"
related_targets: ["src/ui.cpp"]
---

# Dashboard screen, look "Funkcionalismus" (src/ui_func.cpp)

Scope: the main 800×480 1-bit dashboard, second switchable look beside the classic one (src/ui.cpp, kept unchanged). Mode: operate (glance-read from a few steps away).
Audience and job: Jan at home; on the way out: when does my bus leave, what is the weather, what day/name day is it.
Constraints: pure black/white, bitmap fonts from tools/fontgen, every-minute partial refresh (clock + countdown must stay in fixed boxes), Czech copy, Weather Icons.

## Direction contract

THESIS: The next departure is the building's main beam. Brno interwar functionalism (Tugendhat, Výstaviště, Teige's typography): an asymmetric grid of heavy black bars and big numerals, not the category's equal-cards dashboard with a small clock.
OWN-WORLD: Black and white only, used as solid fields: a full-width black band carries time and date reversed out in white; thick 4 px black structural rules divide the field; type is one sans (Inter) in three weights, numerals huge and tabular; departures set in fixed timetable cells whose columns never move (raise from split-flap: fixed cells, rows ranked by time).
STORY: Jan reads the minutes to the next bus first, then the clock, then whether to take a jacket. He trusts the board because nothing moves except the numbers.
FIRST VIEWPORT: Black band top 0–136: clock 96 px white left; right block day bold, date, "Svátek má …". Below: departures take the left 62 % (per board: stop title, a black line block plus a giant "za N min" and its clock time, then a 3-column cell grid of the following departures); a 4 px vertical bar; weather column right: current temp large with icon, hourly rows, next days rows, ruled.
FORM: Brno functionalism, candidate 6 of 7 (Brno stop timetable, tear-off calendar, tram destination LED, ČHMÚ forecast, ČD yellow poster, Brno functionalism, enamel street signs). seed:f684982c07bbb524
FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance
