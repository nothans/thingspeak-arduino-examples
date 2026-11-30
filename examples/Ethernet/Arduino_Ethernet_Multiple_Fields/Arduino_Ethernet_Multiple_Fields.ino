/*
 * Arduino + Ethernet Shield to ThingSpeak, several fields at once
 *
 * Reads A0 and A1 and sends both, plus a status message, to a ThingSpeak channel in one update.
 * Works with an Arduino Uno or Mega and an Ethernet Shield 2 (W5500) or the original Ethernet Shield (W5100).
 *
 * Libraries: "Ethernet" by Arduino and "ThingSpeak" by MathWorks, both in the Library Manager.
 * Put your channel number and Write API Key in secrets.h.
 *
 * Tutorial: https://nothans.com/thingspeak-tutorials/arduino/using-an-arduino-ethernet-shield-to-update-a-thingspeak-channel
 */

#include <SPI.h>
#include <Ethernet.h>
#include "secrets.h"
#include "ThingSpeak.h"   // include after the Ethernet library

byte mac[] = SECRET_MAC;
EthernetClient client;

const unsigned long channelNumber = SECRET_CH_ID;
const char *writeAPIKey = SECRET_WRITE_APIKEY;

void setup() {
  Serial.begin(115200);
  Ethernet.init(10);   // the shield's chip select pin

  Serial.println("Getting an IP address...");
  if (Ethernet.begin(mac) == 0) {
    if (Ethernet.hardwareStatus() == EthernetNoHardware) {
      Serial.println("No Ethernet shield found.");
    } else if (Ethernet.linkStatus() == LinkOFF) {
      Serial.println("The Ethernet cable is not plugged in.");
    } else {
      Serial.println("No answer from DHCP.");
    }
    while (true) delay(1000);
  }
  Serial.print("IP address: ");
  Serial.println(Ethernet.localIP());

  ThingSpeak.begin(client);
}

void loop() {
  Ethernet.maintain();   // renews the DHCP lease when it runs out

  int light = analogRead(A0);
  int temperature = analogRead(A1);

  // Set each field, then send them all in one update.
  ThingSpeak.setField(1, light);
  ThingSpeak.setField(2, temperature);
  ThingSpeak.setStatus("Readings from the Ethernet shield");

  int status = ThingSpeak.writeFields(channelNumber, writeAPIKey);
  if (status == 200) {
    Serial.println("Channel updated.");
  } else {
    Serial.print("ThingSpeak write failed, code ");
    Serial.println(status);
  }

  delay(20000);   // ThingSpeak's free plan takes one update every 15 seconds
}
