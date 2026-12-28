# SmartClock Makefile (Windows & Unix)

ifneq (,$(wildcard .env))
include .env
export
endif

SIM_DIR := .pio/build/sim
OTA_HOST_46CF ?= smartclock-46cf.local
OTA_HOST_4CB9 ?= smartclock-4cb9.local
OTA_HOST ?= $(OTA_HOST_46CF)
PASS_46CF := $(if $(SMARTCLOCK_OTA_PASS_46CF),$(SMARTCLOCK_OTA_PASS_46CF),$(SMARTCLOCK_OTA_PASS))
PASS_4CB9 := $(if $(SMARTCLOCK_OTA_PASS_4CB9),$(SMARTCLOCK_OTA_PASS_4CB9),$(SMARTCLOCK_OTA_PASS))
VIDEO_PORT ?= 9000
HTTP_PORT ?= 8080
FPS ?= 10
SIM_ARGS ?= --no-auth --video-port $(VIDEO_PORT) --http-port $(HTTP_PORT) --fps $(FPS)

MPV_FLAGS := --demuxer=rawvideo --demuxer-rawvideo-w=240 --demuxer-rawvideo-h=240 \
	--demuxer-rawvideo-mp-format=rgb565be --demuxer-rawvideo-fps=$(FPS) \
	--no-cache --untimed --scale=nearest --window-scale=2

FFPLAY_FLAGS := -f rawvideo -pixel_format rgb565be -video_size 240x240 \
	-framerate $(FPS) -vf scale=480:480:flags=neighbor

ifeq ($(OS),Windows_NT)
	SHELL := cmd.exe
	SIM_BIN := $(subst /,\,$(SIM_DIR))/smartclock-sim.exe
	TEST_BIN := $(subst /,\,$(SIM_DIR))/test_clock.exe
	SIM_BUILD_CMD = pwsh -NoProfile -ExecutionPolicy Bypass -File test/pc/sim/build.ps1
	SIM_RESET_CMD = pwsh -NoProfile -Command "Remove-Item -Recurse -Force .sim-fs -ErrorAction SilentlyContinue"
	CLEAN_SIM_CMD = pwsh -NoProfile -Command "Remove-Item -Recurse -Force .pio/build/sim,.sim-fs -ErrorAction SilentlyContinue"
	TEST_CMD = pwsh -NoProfile -ExecutionPolicy Bypass -File test/pc/run.ps1
else
	SIM_BIN := $(SIM_DIR)/smartclock-sim
	SIM_BUILD_CMD = bash test/pc/sim/build.sh
	SIM_RESET_CMD = rm -rf .sim-fs
	CLEAN_SIM_CMD = rm -rf $(SIM_DIR) .sim-fs
	TEST_CMD = bash test/pc/run.sh
endif

.DEFAULT_GOAL := help

.PHONY: help fw upload ota ota-46cf ota-4cb9 ota-all sim-build sim mpv ffplay sim-mpv sim-ffplay sim-reset test clean

help:
	@echo SmartClock targets:
	@echo   make fw          Build ESP8266 firmware (pio run -e smartclock)
	@echo   make upload      Flash firmware over serial
	@echo   make ota         Flash firmware over OTA (OTA_HOST=$(OTA_HOST))
	@echo   make ota-46cf    Flash smartclock-46cf.local over OTA
	@echo   make ota-4cb9    Flash smartclock-4cb9.local over OTA
	@echo   make ota-all     Flash both clocks over OTA
	@echo   make sim-build   Build host simulator
	@echo   make sim         Run host simulator (TCP video :$(VIDEO_PORT), Web UI :$(HTTP_PORT))
	@echo   make mpv         Attach mpv to running simulator (tcp://127.0.0.1:$(VIDEO_PORT))
	@echo   make ffplay      Attach ffplay to running simulator (tcp://127.0.0.1:$(VIDEO_PORT))
	@echo   make sim-mpv     Run simulator piped directly into mpv (+ Web UI :$(HTTP_PORT))
	@echo   make sim-ffplay  Run simulator piped directly into ffplay (+ Web UI :$(HTTP_PORT))
	@echo   make sim-reset   Delete .sim-fs so simulator resets to default settings
	@echo   make test        Run host unit tests (test_clock)
	@echo   make clean       Remove simulator build and .sim-fs

fw:
	pio run -e smartclock

upload:
	pio run -e smartclock -t upload

ota:
	pio run -e smartclock-ota -t upload --upload-port $(OTA_HOST)

ota-46cf: export SMARTCLOCK_OTA_PASS := $(PASS_46CF)
ota-46cf:
	pio run -e smartclock-ota -t upload --upload-port $(OTA_HOST_46CF)

ota-4cb9: export SMARTCLOCK_OTA_PASS := $(PASS_4CB9)
ota-4cb9:
	pio run -e smartclock-ota -t upload --upload-port $(OTA_HOST_4CB9)

ota-all: ota-46cf ota-4cb9

sim-build:
	$(SIM_BUILD_CMD)

sim: sim-build
	$(SIM_BIN) $(SIM_ARGS)

mpv:
	mpv $(MPV_FLAGS) tcp://127.0.0.1:$(VIDEO_PORT)

ffplay:
	ffplay $(FFPLAY_FLAGS) tcp://127.0.0.1:$(VIDEO_PORT)

sim-mpv: sim-build
	$(SIM_BIN) --stdout $(SIM_ARGS) | mpv $(MPV_FLAGS) -

sim-ffplay: sim-build
	$(SIM_BIN) --stdout $(SIM_ARGS) | ffplay $(FFPLAY_FLAGS) -

sim-reset:
	$(SIM_RESET_CMD)

test:
	$(TEST_CMD)

clean:
	$(CLEAN_SIM_CMD)
