ARDUINO_CLI := arduino-cli

PROFILE	= esp32s3-ospi
FQBN	= esp32.esp32.esp32s3
INO	= ats-mini.ino
ELF	= ./build/$(FQBN)/$(INO).elf
PORT	?= /dev/cu.usbmodem1101

DEBUG_LEVEL ?= 0

#
# BLE_POWER_LEVEL : BLE TX power level, for example ESP_PWR_LVL_N12
# WIFI_POWER_LEVEL: WiFi TX power level, for example WIFI_POWER_13dBm
#
DEFINES = -DDEBUG=$(DEBUG_LEVEL)

ifdef LILYGO_SI473X
        DEFINES += -DLILYGO_SI473X
endif

# JS8 NORMAL is temporarily gated during the phys1cs r0.13 port.
# Set ENABLE_JS8_NORMAL=1 to re-enable the preserved implementation.
ENABLE_JS8_NORMAL ?= 0
ifeq ($(ENABLE_JS8_NORMAL),1)
        DEFINES += -DATS_ENABLE_JS8_NORMAL=1
endif

ifdef BLE_POWER_LEVEL
        DEFINES += -DBLE_POWER_LEVEL=$(BLE_POWER_LEVEL)
endif

ifdef WIFI_POWER_LEVEL
        DEFINES += -DWIFI_POWER_LEVEL=$(WIFI_POWER_LEVEL)
endif

OPTIONS = \
	--build-property "compiler.cpp.extra_flags=$(DEFINES)" \
	--warnings all

HEADERS = \
	Common.h Themes.h Menu.h Memories.h Storage.h Display.h Rotary.h \
	Phys1cs.h Phys1csGraphics.h Phys1csFontData.h RfMonitor.h MorseRemote.h \
	AudioDisplayControl.h MultiSpectrumCapture.h \
	Utils.h Button.h EIBI.h EibiTime.h Remote.h BleMode.h TcpMode.h BlePeripheral.h \
	BleUartPeripheral.h BleCentral.h BleHidCentral.h \
	SI4735-fixed.h patch_init.h PatchParser.h Patches.h Splash.h Ota.h \
	$(wildcard Page*.h) \
	src/DecoderMenuUi.h src/DecoderPageLayout.h \
	$(wildcard src/audio/*.h src/radio/*.h src/cw/*.h src/rtty/*.h src/navtex/*.h src/wefax/*.h src/ftx/*.h src/js8/*.h src/ftx/ft8_lib/common/*.h src/ftx/ft8_lib/fft/*.h src/ftx/ft8_lib/ft8/*.h)

SRC = \
	$(INO) Utils.cpp Rotary.cpp Button.cpp Draw.cpp Menu.cpp Memories.cpp Phys1cs.cpp Phys1csGraphics.cpp RfMonitor.cpp MorseRemote.cpp \
	AudioDisplayControl.cpp MultiSpectrumCapture.cpp \
	Station.cpp Battery.cpp Storage.cpp Themes.cpp Remote.cpp \
	Network.cpp Patches.cpp Ota.cpp Splash.cpp EIBI.cpp Scan.cpp About.cpp BleMode.cpp TcpMode.cpp \
	BlePeripheral.cpp BleUartPeripheral.cpp \
	BleCentral.cpp BleHidCentral.cpp \
	$(wildcard Layout-*.cpp) \
	$(wildcard src/audio/*.cpp src/radio/*.cpp src/cw/*.cpp src/rtty/*.cpp src/navtex/*.cpp src/wefax/*.cpp src/ftx/*.cpp src/js8/*.cpp src/ftx/ft8_lib/common/*.c src/ftx/ft8_lib/fft/*.c src/ftx/ft8_lib/ft8/*.c)

all: build

help:
	@echo 'Run this command to upload the firmware to your radio:'
	@echo
	@echo '  make upload PORT=/dev/cu.usbmodem1101'
	@echo

build: $(ELF)

$(ELF): $(INO) $(SRC) $(HEADERS)
	$(ARDUINO_CLI) compile -e -p $(PROFILE) $(OPTIONS)

upload: build
	$(ARDUINO_CLI) upload -m $(PROFILE) -p $(PORT)

clean:
	$(ARDUINO_CLI) cache clean
	rm -Rf ./build/


.PHONY: all help build upload clean
