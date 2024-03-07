# idf.py doesn't like sh
SHELL := /bin/bash

TARGET=hello_world

# ESP IDF only works with full path
DIR_B = $(shell realpath ${CURDIR}/build)
DIR_BUILD_TOOLS = ${DIR_B}/.tools
DIR_IDF_BUILD = ${DIR_B}

ESP_IDF_VERSION = v5.4.1

IDF_TOOLS_PATH=${DIR_BUILD_TOOLS}/esp_${ESP_IDF_VERSION}/esp
IDF_PATH=${IDF_TOOLS_PATH}/idf

BIN_FILE=${DIR_IDF_BUILD}/${TARGET}.bin
ESP_ENV_FILE = ${IDF_TOOLS_PATH}/.esp.env

FLAG_ESP_INSTALLED = ${IDF_TOOLS_PATH}/.esp-installed
FLAG_SYSTEM_PACKAGES_INSTALLED = ${DIR_BUILD_TOOLS}/.system-packages-installed

FLASH_PORT ?= /dev/ttyUSB0
FLASH_BAUD ?= 921600
FLASH_SIZE ?= 16MB
FLASH_ARGS=--chip esp32 -p ${FLASH_PORT} -b ${FLASH_BAUD} --before=default_reset --after=hard_reset write_flash --flash_mode dio --flash_freq 40m --flash_size ${FLASH_SIZE}


all: build
.PHONY: build build-all installed-esp-idf installed-system-packages generate-images flash flash-only flash-only-with-bootloader monitor

# one shell needed for "build" target (will affect all other targets, so -ex must be added)
# -a: export all variables sourced in from a file (ESP_ENV_FILE)
.ONESHELL:
.SHELLFLAGS = -eca

${FLAG_ESP_INSTALLED}:
	mkdir -p ${IDF_TOOLS_PATH}
	git clone --depth=1 --recursive --shallow-submodules -b ${ESP_IDF_VERSION} https://github.com/espressif/esp-idf.git ${IDF_PATH}
	${IDF_PATH}/install.sh esp32
	touch ${FLAG_ESP_INSTALLED}

${ESP_ENV_FILE}: ${FLAG_ESP_INSTALLED}
	source ${IDF_PATH}/export.sh
	env | grep -P '^(ESP|IDF|PATH)[_A-Z]*=' > ${ESP_ENV_FILE}

${FLAG_SYSTEM_PACKAGES_INSTALLED}:
	mkdir -p ${DIR_BUILD_TOOLS}
	tools/install-build-tools.sh
	touch ${FLAG_SYSTEM_PACKAGES_INSTALLED}

installed-system-packages: ${FLAG_SYSTEM_PACKAGES_INSTALLED}
installed-esp-idf: installed-system-packages ${FLAG_ESP_INSTALLED} ${ESP_ENV_FILE}

build: installed-esp-idf
	source ${ESP_ENV_FILE}
	idf.py app size

build-all: installed-esp-idf
	source ${ESP_ENV_FILE}
	idf.py build size

flash-only:
	source ${ESP_ENV_FILE}
	cd ${DIR_IDF_BUILD}
	esptool.py ${FLASH_ARGS} 0x10000 ${TARGET}.bin

flash-only-with-bootloader:
	source ${ESP_ENV_FILE}
	cd ${DIR_IDF_BUILD}
	esptool.py ${FLASH_ARGS} 0x10000 ${TARGET}.bin \
			0x1000 bootloader/bootloader.bin \
			0x8000 partition_table/partition-table.bin

flash: build flash-only

flash-erase:
	python -m esptool --chip esp32 erase_flash --force

monitor:
	source ${ESP_ENV_FILE}
	tools/wrap-sigint-monitor.sh

clean:
	source ${ESP_ENV_FILE}
	idf.py ${IDF_ARGS} clean
	rm -f sdkconfig
	rm -f main/build-info.hpp
	rm -rf sdkconfig

clean-all:
# keep hidden folders (DIR_BUILD_TOOLS)
# WARNING: Never calls "idf.py fullclean" as it removes them
	rm -rf build/*
	rm -f build/.* 2>/dev/null || true
	rm -rf main/generated assets/fonts/output
	rm -rf managed_components
	rm -rf sdkconfig

enter-esp-env:
	source ${ESP_ENV_FILE}
	@bash

print-%  : ; @echo $($*)
