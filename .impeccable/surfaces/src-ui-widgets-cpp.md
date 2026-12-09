---
version: 1
slug: "src-ui-widgets-cpp"
primary_target: "src/ui_widgets.cpp"
related_targets: ["src/ui.cpp"]
---

# Dashboard screen, look "Widgety" (src/ui_widgets.cpp)

Scope: the main 800×480 1-bit dashboard, second switchable look beside the classic one (src/ui.cpp). Mode: operate, glance-read. Replaces the rejected "Funkcionalismus" try (Jan: "mid"; wants function first, no cultural theming).

## Direction contract

THESIS: A phone home screen of widgets (iOS / Windows Phone, Jan's own reference): each question gets its own tile, fixed place, one big value.
OWN-WORLD: Black tiles for "now" (clock, weather now), 3 px outlined tiles for lists (departures, forecast); rounded 20 px corners or square (widgetRadius, Jan undecided); Inter bitmap fonts; line numbers as black rounded badges.
STORY: Jan finds the minutes to the next bus in the top-right tile, time and name day top-left, weather bottom row, without reading anything else.
FIRST VIEWPORT: 3-column grid, 14 px margin, 12 px gaps. Row 1: clock tile (day, date, clock 112 px (read from 2.5 m), name day / warning pill) | departures (wide tile with 1 board: big badge + "N min" + list in 2 cols; two narrow tiles with 2 boards). Row 2: weather now (dark) | forecast wide (4 hours | 4 days).
FORM: user-pinned direction: "něco ve stylu widgetů v iOS nebo Windows Phone". seed: none (pinned)
FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance
