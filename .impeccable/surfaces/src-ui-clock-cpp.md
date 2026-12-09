---
version: 1
slug: "src-ui-clock-cpp"
primary_target: "src/ui_clock.cpp"
related_targets: ["src/ui.cpp"]
---

# Dashboard screen, look "Hodiny" (src/ui_clock.cpp)

Scope: third look, cycled with button D2 (Klasický → Widgety → Hodiny). Mode: operate, read from ~2.5 m. Jan pinned the content: one big clock, below it a few weather icons, the next three departures, the date.

## Direction contract

THESIS: A wall clock first; the dashboard is the caption under it.
OWN-WORLD: Black and white, square shapes, 3 px rules, Inter bitmap fonts; clock digits 260 px (FONT_GIANT); line numbers in filled square badges.
STORY: Jan reads the time from across the room, then the next bus and whether it's cold.
FIRST VIEWPORT: Giant clock centred (260 px, baseline 250), then three centred text lines: date (28 px), weather in words (now, today, tomorrow), next three departures ("8 za 2 min"). No icons, rules or name day (Jan: more minimal, more in text). Warning line only when needed.
FORM: user-pinned (Jan's own description). seed: none (pinned)
FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance
