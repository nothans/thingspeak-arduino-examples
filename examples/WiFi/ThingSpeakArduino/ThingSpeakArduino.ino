// Send two analog readings to a ThingSpeak channel every 20 seconds, over HTTPS.
// Board: Arduino UNO R4 WiFi. For a MKR WiFi 1010 or Nano 33 IoT, change the WiFiS3.h line to
// #include <WiFiNINA.h>; nothing else changes.
// Put your Wi-Fi name and password and your channel's number and Write API Key in arduino_secrets.h.

#include <WiFiS3.h>
#include "arduino_secrets.h"

#define TS_ENABLE_SSL      // send over HTTPS; this line goes before the ThingSpeak include
#include <ThingSpeak.h>    // the ThingSpeak library always comes after the Wi-Fi include

#if defined(ARDUINO_UNOWIFIR4)
// On the UNO R4 WiFi (Arduino UNO R4 Boards 1.6.0), WiFiSSLClient's peek() asks the Wi-Fi module for the next byte
// instead of looking at the bytes the board has already received, so the ThingSpeak library reads every reply's status
// as 0 although the update was stored. This client peeks at the received bytes instead.
// Reported as https://github.com/arduino/ArduinoCore-renesas/issues/563; remove this once a core release fixes it.
class R4SSLClient : public WiFiSSLClient {
public:
  int peek() override {
    if (available() <= 0) {  // available() also fetches waiting bytes into the receive buffer
      return -1;
    }
    return rx_buffer->peek();
  }
};
R4SSLClient client;
#else
WiFiSSLClient client;
#endif

const unsigned long SEND_EVERY_MS = 20000;  // a free ThingSpeak account takes one update every 15 seconds

void connectWiFi() {
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("Connecting to ");
    Serial.println(SECRET_SSID);
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    delay(5000);
  }
  Serial.println("Wi-Fi connected");
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {
    // wait up to 3 seconds for the Serial Monitor, then carry on without it
  }
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("No Wi-Fi module found. Check the board you selected.");
    while (true) {
    }
  }
  ThingSpeak.begin(client);
}

void loop() {
  connectWiFi();

  int a0 = analogRead(A0);
  int a1 = analogRead(A1);
  ThingSpeak.setField(1, a0);
  ThingSpeak.setField(2, a1);

  int status = ThingSpeak.writeFields(SECRET_CH_ID, SECRET_WRITE_APIKEY);
  if (status == 200) {
    Serial.print("Sent A0=");
    Serial.print(a0);
    Serial.print(" A1=");
    Serial.println(a1);
  } else {
    Serial.print("ThingSpeak error ");
    Serial.println(status);
  }

  delay(SEND_EVERY_MS);
}
