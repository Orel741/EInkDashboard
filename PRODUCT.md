# Product

<!-- impeccable:product-schema 1 -->

## Platform

embedded (800×480 1-bit e-ink panel, firmware drawn with Adafruit GFX; not a web page)

## Users
One household in Brno (Jan). The panel hangs at home and is read in passing: a glance on the way out of the door in the morning ("when does my tram leave, do I need a jacket"), and in the afternoon or at weekends a glance before heading into town.

## Product Purpose
A wall/desk display that answers three glance questions without picking up a phone: what time it is, what the weather does today and the next days in Brno, and when the next public-transport departures leave from the stops Jan actually uses. Success is that the answer is readable from a few steps away in under two seconds.

## Positioning
Custom firmware for a TRMNL 7.5" DIY kit, not the TRMNL cloud service: data comes straight from Open-Meteo and IDOS (IDS JMK), the board set switches automatically between weekday mornings and the rest of the day, and the clock ticks every minute on battery via partial refresh.

## Operating Context
- Weekday mornings (Mon–Fri before 12:00): Vlhká platform 2 line 67 → Vozovna Komín, and Autobusové nádraží platform 4 line 77 → Areál Slatina.
- Afternoons, evenings and weekends: Vlhká platform 2, all lines → Hlavní nádraží.
- Night pause (0–5 h): no updates.
- Buttons: D1 refresh now, D2 device status page, D4 settings portal (Wi-Fi AP "EInk-Dashboard").
- Settings (Wi-Fi, stops, hours, look) are edited only on the device's own captive portal.

## Capabilities and Constraints
- 800×480, pure black and white, no greys (dither only if ever needed). Full refresh flashes; partial refresh every minute redraws only changed pixels, so the clock and "minutes" areas should stay geometrically stable.
- Fonts are pre-rendered bitmaps (tools/fontgen/gen_fonts.py, Inter + Weather Icons, Czech glyphs). Any new size or face must be generated there and fit in flash.
- 2000 mAh battery: deep sleep between redraws; battery and "updated at" are not shown on the main screen, only on the D2 status page and as a warning under 10 %.
- All UI text is Czech.

## Brand Commitments
- Weather icons: Weather Icons (Erik Flowers), chosen by Jan.
- The original ("klasický") layout stays available; new looks are added as switchable variants, never as replacements.

## Evidence on Hand
Real departure and weather fixtures in tools/preview/fixtures; the host preview (tools/preview, `make`) renders PNGs of every screen.

## Product Principles
1. Glanceable from across the room beats complete.
2. Next departure first: the nearest time is the most important number on the screen.
3. Quiet when nothing changes: stable layout so partial refreshes stay clean.
4. Czech, local, personal: Jan's stops, Brno weather, Czech calendar (name day).
