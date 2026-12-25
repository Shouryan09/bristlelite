#!/bin/sh
# Starts the app on this computer. Bluetooth needs Chrome.
cd "$(dirname "$0")" && echo "Open http://localhost:8080 in Chrome. Press Control-C to stop." && exec python3 -m http.server 8080 --bind 127.0.0.1
