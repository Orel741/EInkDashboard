# E-ink dashboard

Vlastní firmware pro **TRMNL 7.5" (OG) DIY kit** (Seeed XIAO ESP32-S3 Plus, černobílý panel 800×480 s řadičem UC8179 / GDEY075T7). Zobrazuje:

- **počasí pro Brno** (Open-Meteo, bez API klíče): aktuální stav, dnešní max/min, výhled po 3 hodinách a další 3 dny,
- **odjezdy MHD IDS JMK** z vybraných zastávek, včetně zpoždění (z IDOS),
- **bodové hodiny**, které se každou minutu překreslí částečným refreshem.

Stav baterie se ukazuje jen tlačítkem D2, pod 10 % displej sám upozorní, ať ho nabiješ.

![Ráno ve všední den](docs/rano.png)
![Odpoledne a víkend](docs/odpoledne.png)

Pod datem je i **svátek** („Svátek má Ondřej“, podle českého kalendáře).

### Další vzhledy: „Widgety“ a „Hodiny“

Přepínají se tlačítkem **D2** nebo na nastavovací stránce (pole **Vzhled**). Klasický vzhled zůstává výchozí.

![Hodiny](docs/hodiny.png)
![Widgety](docs/widgety.png)

## Výchozí nastavení

| Kdy | Tabule |
|---|---|
| Po–Pá do 12:00 | Vlhká → Vozovna Komín (linka 67, nástupiště 2 „> město“) |
| | Autobusové nádraží → Areál Slatina (linka 77, nástupiště 4 „> Tržní, Černovice“) |
| jinak a o víkendu | Vlhká → Hlavní nádraží (všechny linky z nástupiště 2) |

Odjezdy se stahují každých 5 minut, v noci (0–5 h) se displej neaktualizuje. Všechno jde změnit na nastavovací stránce.

## Tlačítka

| Tlačítko | Co dělá |
|---|---|
| D1 | obnoví data hned |
| D2 | přepne na další vzhled (Klasický → Widgety → Hodiny); podržet asi 1 s = stav zařízení (baterie, Wi-Fi, paměť) |
| D4 | otevře nastavení |

## Nastavení (Wi-Fi, zastávky, časy)

Při prvním spuštění nebo po stisku **D4** displej vytvoří vlastní Wi-Fi síť **EInk-Dashboard**. Připoj se k ní telefonem, stránka s nastavením se otevře sama (jinak `http://192.168.4.1`). Heslo k Wi-Fi se ukládá jen do ESP32, nikam jinam.

Na stránce jde nastavit Wi-Fi, místo pro počasí, interval obnovy, ranní hodiny, noční pauzu, hodiny a až 3 tabule pro ráno a 3 pro zbytek dne. U tabule je zastávka (název jako v IDOS), číslo nástupiště (0 = všechna) a linky (čárkou oddělené, prázdné = všechny). Tlačítko **Najít** vypíše nástupiště a linky zastávky.

## Refresh panelu

- Data (každých `refreshMin` minut): **plný refresh**, panel na chvíli problikne a vyčistí „duchy“.
- Hodiny (každou minutu mezi tím): **částečný refresh**, mění se jen pixely, které se liší (číslice hodin, „za N min“). ESP32 se probudí bez Wi-Fi, obrazovku vykreslí z dat v RTC paměti a zase usne.
- Nejpozději po `maxPartial` (výchozí 5) částečných refreshích přijde plný.

## Sestavení a nahrání

Potřeba je [PlatformIO](https://platformio.org/install/cli).

```sh
pio run -t upload       # přeloží a nahraje přes USB-C
pio device monitor      # výpis z ESP32
```

Když se nahrání nechytne: podrž **BOOT** na XIAO, zmáčkni **RESET**, pusť BOOT a zkus to znovu.

## Náhled bez displeje

`tools/preview` přeloží vykreslování a parsery na PC, spustí testy a uloží PNG do `tools/preview/out/`:

```sh
cd tools/preview && make
```

## Zdroje dat

- Odjezdy: veřejná odjezdová tabule [IDOS pro IDS JMK](https://idos.cz/idsjmk/odjezdy/) (`?f=<zastávka>`). Stránka obsahuje asi 30 nejbližších odjezdů jako JSON (linka, nástupiště, cíl, čas, zpoždění). Pokud IDOS změní formát, tabule ukáže „Odjezdy se nepodařilo načíst“ a je potřeba upravit `src/departures.cpp`.
- Hledání nástupišť v nastavení: `www.idsjmk.cz/api/departures/busstop-by-name`.
- Počasí: [Open-Meteo](https://open-meteo.com/).

Inspirace: [Dzarda7/esp_salina](https://github.com/Dzarda7/esp_salina), [milos-janda/ttgo-odjezdy-dpmb](https://github.com/milos-janda/ttgo-odjezdy-dpmb), [lmarzen/esp32-weather-epd](https://github.com/lmarzen/esp32-weather-epd).

## Písma a ikony

- Text: [Inter](https://github.com/rsms/inter) (SIL OFL 1.1).
- Ikony počasí: [Weather Icons](https://github.com/erikflowers/weather-icons) od Erika Flowerse (SIL OFL 1.1).

Obojí převádí `tools/fontgen/gen_fonts.py` na 1bitové bitmapy v `src/fonts.cpp`.
