# Host preview of the dashboard: make (needs g++, git, python3 with Pillow)
LIBS := .libs
SRC := ../../src
CXXFLAGS := -std=c++17 -O1 -Wall -Wno-unused-function -DARDUINO=100 -DARDUINOJSON_ENABLE_ARDUINO_STRING=0 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0 -DARDUINOJSON_ENABLE_PROGMEM=0 -Ishim \
  -I$(LIBS)/Adafruit-GFX-Library/src -I$(LIBS)/ArduinoJson/src -I$(SRC)
SOURCES := preview.cpp $(SRC)/settings.cpp $(SRC)/departures.cpp $(SRC)/weather.cpp $(SRC)/ui.cpp $(SRC)/ui_widgets.cpp $(SRC)/ui_clock.cpp $(SRC)/icons.cpp $(SRC)/font.cpp $(SRC)/fonts.cpp $(SRC)/namedays.cpp $(SRC)/cat.cpp \
  $(LIBS)/Adafruit-GFX-Library/src/Adafruit_GFX.cpp

all: out/odpoledne.png

$(LIBS):
	mkdir -p $(LIBS)
	git clone -q --depth 1 https://github.com/adafruit/Adafruit-GFX-Library $(LIBS)/Adafruit-GFX-Library
	git clone -q --depth 1 --branch v7.4.2 https://github.com/bblanchon/ArduinoJson $(LIBS)/ArduinoJson

preview: $(LIBS) $(SOURCES)
	g++ $(CXXFLAGS) $(SOURCES) -o $@

out/odpoledne.png: preview fixtures/*
	mkdir -p out
	./preview fixtures out
	python3 -c "import glob; from PIL import Image; [Image.open(p).convert('L').save(p[:-3]+'png') for p in glob.glob('out/*.pbm')]"
	rm -f out/*.pbm

clean:
	rm -rf preview out
.PHONY: all clean
