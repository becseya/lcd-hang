#!/bin/bash

# This script wraps ESP-IDF monitor so it can be exited with Ctrl+C instead of Ctrl+T+X

on_sigint() {
    echo "Interrupted by user"
    kill $(pgrep -f idf.py)
}

faketty () {
    script -qefc "$(printf "%q " "$@")" /dev/null
}

trap 'on_sigint' SIGINT
(faketty idf.py monitor)&
wait
