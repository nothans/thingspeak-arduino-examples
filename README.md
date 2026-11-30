# ThingSpeak Arduino examples

Arduino sketches that send data to a [ThingSpeak](https://thingspeak.mathworks.com/) channel from Wi-Fi and Ethernet boards, and take commands from a ThingSpeak TalkBack queue.
The data sketches use the official [ThingSpeak library](https://github.com/mathworks/thingspeak-arduino) by MathWorks.

[![compile](https://github.com/nothans/thingspeak-arduino-examples/actions/workflows/compile.yml/badge.svg)](https://github.com/nothans/thingspeak-arduino-examples/actions/workflows/compile.yml) [![License: MIT](https://img.shields.io/badge/license-MIT-yellow)](LICENSE)

The Wi-Fi sketches run on the Arduino UNO R4 WiFi, MKR WiFi 1010, and Nano 33 IoT, and talk to ThingSpeak over HTTPS.
The Ethernet sketches run on an Uno or Mega with an Ethernet shield, over HTTP.

## Quick start

1. In the Arduino IDE 2, install the board package from the Boards Manager: **Arduino UNO R4 Boards** for the UNO R4 WiFi, or **Arduino SAMD Boards** for the MKR WiFi 1010 and Nano 33 IoT.
2. Install **ThingSpeak by MathWorks** from the Library Manager, plus **WiFiNINA** for the MKR WiFi 1010 or Nano 33 IoT.
3. Create a channel at [thingspeak.mathworks.com](https://thingspeak.mathworks.com/) with Field 1 and Field 2 turned on.
4. Open `examples/WiFi/ThingSpeakArduino` and fill in `arduino_secrets.h` with the Wi-Fi name and password, the channel number, and the Write API Key.
5. Upload, then open the Serial Monitor at 115200 baud.
   Each line shows the two readings sent, or the library's status code when a write fails.

The same steps with [arduino-cli](https://arduino.github.io/arduino-cli/) for an UNO R4 WiFi, after filling in `arduino_secrets.h` (put your board's port after `-p`):

```sh
arduino-cli core install arduino:renesas_uno
arduino-cli lib install ThingSpeak
arduino-cli compile --upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi examples/WiFi/ThingSpeakArduino
arduino-cli monitor -p COM5 -c baudrate=115200
```

## Example

The part of `ThingSpeakArduino` that sends two analog readings in one update every 20 seconds (excerpt):

```cpp
int a0 = analogRead(A0);
int a1 = analogRead(A1);
ThingSpeak.setField(1, a0);
ThingSpeak.setField(2, a1);

int status = ThingSpeak.writeFields(SECRET_CH_ID, SECRET_WRITE_APIKEY);
```

## Sketches

| Sketch | Boards | What it does |
|---|---|---|
| [`WiFi/ThingSpeakArduino`](examples/WiFi/ThingSpeakArduino) | UNO R4 WiFi, MKR WiFi 1010, Nano 33 IoT | Sends A0 and A1 to Fields 1 and 2 over HTTPS |
| [`WiFi/TalkBack_LED`](examples/WiFi/TalkBack_LED) | UNO R4 WiFi, MKR WiFi 1010, Nano 33 IoT | Turns the built-in LED on and off with `LED_ON` and `LED_OFF` commands from a TalkBack queue, over HTTPS |
| [`Ethernet/Arduino_Ethernet_to_ThingSpeak`](examples/Ethernet/Arduino_Ethernet_to_ThingSpeak) | Uno, Mega 2560, UNO R4 Minima, with an Ethernet shield (W5100 or W5500) | Sends A0 to Field 1 |
| [`Ethernet/Arduino_Ethernet_Multiple_Fields`](examples/Ethernet/Arduino_Ethernet_Multiple_Fields) | Uno, Mega 2560, UNO R4 Minima, with an Ethernet shield (W5100 or W5500) | Sends A0, A1, and a status message in one update |

- The Wi-Fi sketches are written for the UNO R4 WiFi; for the MKR WiFi 1010 or Nano 33 IoT, change `#include <WiFiS3.h>` to `#include <WiFiNINA.h>`, and nothing else changes
- Every sketch prints why a request failed: the library's status code, or TalkBack's reply
- `TalkBack_LED` asks for the next command every 15 seconds; ThingSpeak removes each command from the queue as it hands it out

## Tested

- Run on an UNO R4 WiFi (Wi-Fi firmware 0.4.1) on 2026-11-30. `ThingSpeakArduino` sent four updates in 75 seconds, and `TalkBack_LED` ran two queued commands:

  ```text
  Wi-Fi connected
  Sent A0=306 A1=337
  Wi-Fi connected
  Sent A0=312 A1=341
  ```

  ```text
  Connecting to <your network>
  LED_ON: the LED is on.
  LED_OFF: the LED is off.
  ```

- The MKR WiFi 1010, Nano 33 IoT, and Ethernet sketches were compiled, not run on a board.
- Compiled on 2026-11-30 for every board in the table with arduino-cli 1.6.0 (cores renesas_uno 1.6.0, samd 1.8.14, avr 1.8.8; ThingSpeak 2.1.1, WiFiNINA 2.1.1, Ethernet 2.0.2), with no compiler warnings from the sketches.
- `tools/compile.sh` also checks that each Wi-Fi data sketch uses a secure client and that the library did not fall back to HTTP.
  A control build that must fall back does, and two broken copies (a plain client, the library included before the Wi-Fi header) each fail the check.
- `TalkBack_LED`'s request, sent byte for byte to `api.thingspeak.com` with a wrong key, got the documented `401` and `error_auth_required`, which the sketch reports.

## Limits

- The free ThingSpeak plan accepts one channel update every 15 seconds.
- On the UNO R4 WiFi, `WiFiSSLClient::peek()` in Arduino UNO R4 Boards 1.6.0 asks the Wi-Fi module instead of reading the bytes already received, so the ThingSpeak library reports `0` for every HTTPS update even though it is stored ([arduino/ArduinoCore-renesas#563](https://github.com/arduino/ArduinoCore-renesas/issues/563)).
  `ThingSpeakArduino` includes a small client that works around it on that board.
- The Ethernet shields have no TLS, so the Ethernet sketches send over HTTP, and the Write API Key crosses the network in the clear.
- `TalkBack_LED` knows two commands, `LED_ON` and `LED_OFF`, matched exactly; anything else is printed and skipped.

## Documentation

- [Send Data to ThingSpeak with Arduino](https://nothans.com/thingspeak-tutorials/arduino/send-data-to-thingspeak-with-arduino): the step-by-step tutorial for the Wi-Fi boards
- [Using an Arduino + Ethernet Shield to Update a ThingSpeak Channel](https://nothans.com/thingspeak-tutorials/arduino/using-an-arduino-ethernet-shield-to-update-a-thingspeak-channel): the tutorial for the Ethernet sketches
- [TalkBack App](https://www.mathworks.com/help/thingspeak/talkback-app.html) and [Execute TalkBack Command](https://www.mathworks.com/help/thingspeak/executetalkbackcommand.html) in the ThingSpeak documentation
- [ThingSpeak library for Arduino](https://github.com/mathworks/thingspeak-arduino): the library's API and more examples
- [thingspeak-esp-examples](https://github.com/nothans/thingspeak-esp-examples): the same idea for the ESP32 and ESP8266

## Development

`sh tools/compile.sh` builds every sketch for every board it names and runs the HTTPS checks.
It needs arduino-cli with the cores and libraries listed at the top of the script, and CI runs it on every push and once a month.

## License

[MIT](LICENSE)
