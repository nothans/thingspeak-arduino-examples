#!/bin/sh
# Compile every sketch for every board it names, with arduino-cli.
# The Wi-Fi sketches name the UNO R4 WiFi's WiFiS3.h; for the MKR WiFi 1010 and Nano 33 IoT this builds a copy with
# WiFiNINA.h, the one-line change the sketches describe.
# For sketches that use the ThingSpeak library over HTTPS, it checks that the sketch declares a WiFiSSLClient, and it
# checks the binary for the library's
# "doesn't support SSL" message, which is compiled in only when the library falls back to HTTP. A control build
# (an Ethernet client asking for HTTPS) must contain that message, so the check is known to work.
#
# Needs: arduino-cli, the cores arduino:renesas_uno, arduino:samd, arduino:avr, and the libraries
# ThingSpeak, WiFiNINA, Ethernet.
# Usage: sh tools/compile.sh   (set ARDUINO_CLI to the arduino-cli path and ARDUINO_CONFIG to a config file if needed)

CLI="${ARDUINO_CLI:-arduino-cli}"
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d) || exit 2
trap 'rm -rf "$WORK"' EXIT
fail=0

cli() {
  if [ -n "$ARDUINO_CONFIG" ]; then "$CLI" --config-file "$ARDUINO_CONFIG" "$@"; else "$CLI" "$@"; fi
}

# build <sketch dir, under examples/ or absolute> <fqbn> <wifi header or -> <https check: yes, no, control>
build() {
  sketch=$1; fqbn=$2; header=$3; check=$4
  case "$sketch" in /*) src="$sketch" ;; *) src="$ROOT/examples/$sketch" ;; esac
  name=$(basename "$sketch")
  tag=$(echo "$name-$fqbn" | tr ':' '_')
  dir="$WORK/$tag/$name"
  out="$WORK/$tag/out"
  mkdir -p "$dir"
  cp "$src"/* "$dir/"
  if [ "$header" != "-" ]; then
    sed "s|#include <WiFiS3.h>|#include <$header>|" "$src/$name.ino" > "$dir/$name.ino"
  fi
  if [ "$check" = yes ] && ! grep -q "^WiFiSSLClient client;" "$dir/$name.ino"; then
    echo "FAIL $sketch on $fqbn: an HTTPS sketch must use WiFiSSLClient"
    fail=1
    return
  fi
  if ! cli compile --warnings default --fqbn "$fqbn" --output-dir "$out" "$dir" > "$WORK/$tag.log" 2>&1; then
    echo "FAIL $sketch on $fqbn: compile error"
    tail -20 "$WORK/$tag.log"
    fail=1
    return
  fi
  if grep -q "warning:" "$WORK/$tag.log" && grep "warning:" "$WORK/$tag.log" | grep -q "$name"; then
    echo "FAIL $sketch on $fqbn: the sketch has compiler warnings"
    grep "warning:" "$WORK/$tag.log" | grep "$name"
    fail=1
    return
  fi
  size=$(grep -o "Sketch uses [0-9]* bytes ([0-9]*%)" "$WORK/$tag.log")
  if grep -q -a "support SSL connection" "$out"/*.bin "$out"/*.hex 2>/dev/null; then fallback=yes; else fallback=no; fi
  if [ "$check" = yes ] && [ $fallback = yes ]; then
    echo "FAIL $sketch on $fqbn: the ThingSpeak library falls back to HTTP"
    fail=1
    return
  fi
  if [ "$check" = control ] && [ $fallback = no ]; then
    echo "FAIL control on $fqbn: no HTTP fallback message, so the HTTPS check cannot see a fallback"
    fail=1
    return
  fi
  echo "ok   $sketch on $fqbn ($size)"
}

for board in "arduino:renesas_uno:unor4wifi -" "arduino:samd:mkrwifi1010 WiFiNINA.h" "arduino:samd:nano_33_iot WiFiNINA.h"; do
  set -- $board
  build WiFi/ThingSpeakArduino "$1" "$2" yes
  build WiFi/TalkBack_LED "$1" "$2" no
done
for fqbn in arduino:avr:uno arduino:avr:mega arduino:renesas_uno:minima; do
  build Ethernet/Arduino_Ethernet_to_ThingSpeak "$fqbn" - no
  build Ethernet/Arduino_Ethernet_Multiple_Fields "$fqbn" - no
done

# The control: an Ethernet client asking the library for HTTPS, which it cannot give.
ctl="$WORK/control-src/Control"
mkdir -p "$ctl"
cat > "$ctl/Control.ino" <<'EOF'
#include <Ethernet.h>
#define TS_ENABLE_SSL
#include <ThingSpeak.h>
EthernetClient client;
void setup() { ThingSpeak.begin(client); }
void loop() { ThingSpeak.writeField(1, 1, 1, "KEY"); delay(20000); }
EOF
build "$ctl" arduino:avr:uno - control

exit $fail
