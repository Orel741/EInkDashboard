---
version: 1
slug: "src-ui-timeline-cpp"
primary_target: "src/ui_timeline.cpp"
related_targets: ["src/ui.cpp"]
---

# Dashboard screen, look "Časová osa" (src/ui_timeline.cpp)

Scope: third switchable look (classic and "Widgety" stay). Mode: operate, read from ~2.5 m. Jan picked the timeline idea; rounded/shaded widgets rejected.

## Direction contract

THESIS: Departures are positions on a time axis from "teď", so gaps and bunches read at a glance instead of a list of times.
OWN-WORLD: Black and white, square corners only, 3 px rules between bands, Inter bitmap fonts; line numbers as square badges (next one filled black, others outlined) on stems down to the axis.
STORY: Jan reads the clock, then "8 za 2 min · 20:20" top right of the board, then sees how the next half hour is spaced.
FIRST VIEWPORT: Top band 0–128: clock 112 px, day/date/name day, weather now right. Middle: one timeline per board (two stacked in the morning), axis 30–90 min, 10-minute ticks. Bottom strip: 4 hourly + 4 days.
FORM: user-pinned: "zkus tu časovou osu" (option A from the text proposals). seed: none (pinned)
FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance
