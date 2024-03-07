#!/bin/bash

set -euxo pipefail

if [ "$EUID" -ne 0 ]; then
    exec sudo -s "$0" "$@"
fi

apt-get update

# https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/linux-macos-setup.html#step-1-install-prerequisites
apt-get install -y \
    git wget flex bison gperf python3 python3-pip python3-venv cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0
