// Turn the board's LED on and off from a ThingSpeak TalkBack queue, over HTTPS.
// Board: Arduino UNO R4 WiFi. For a MKR WiFi 1010 or Nano 33 IoT, change the WiFiS3.h line to
// #include <WiFiNINA.h>; nothing else changes.
// In ThingSpeak, open Apps, TalkBack, New TalkBack, and queue the commands LED_ON and LED_OFF.
// Put your Wi-Fi name and password and your TalkBack's ID and API Key in arduino_secrets.h.

#include <WiFiS3.h>
#include "arduino_secrets.h"

WiFiSSLClient client;

const char HOST[] = "api.thingspeak.com";
const unsigned long CHECK_EVERY_MS = 15000;  // how often to ask for the next command
const unsigned long REPLY_TIMEOUT_MS = 10000;

void connectWiFi() {
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("Connecting to ");
    Serial.println(SECRET_SSID);
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    delay(5000);
  }
}

// Runs the next command in the TalkBack queue and returns it, or returns "" when the queue is empty.
// Returns "?" when the request fails, after printing why.
String executeNextCommand() {
  if (!client.connect(HOST, 443)) {
    Serial.println("Could not connect to ThingSpeak.");
    return "?";
  }

  String body = String("api_key=") + SECRET_TALKBACK_KEY;
  // HTTP/1.0 keeps the reply simple: no chunked encoding, and the server closes the connection at the end.
  client.print("POST /talkbacks/");
  client.print(SECRET_TALKBACK_ID);
  client.println("/commands/execute HTTP/1.0");
  client.print("Host: ");
  client.println(HOST);
  client.println("Content-Type: application/x-www-form-urlencoded");
  client.print("Content-Length: ");
  client.println(body.length());
  client.println("Connection: close");
  client.println();
  client.print(body);

  client.setTimeout(REPLY_TIMEOUT_MS);
  String statusLine = client.readStringUntil('\n');  // like "HTTP/1.1 200 OK"
  while (true) {                                      // skip the headers, which end with an empty line
    String header = client.readStringUntil('\n');
    if (header.length() <= 1) {
      break;
    }
  }
  String reply = client.readString();  // the command, or nothing when the queue is empty
  client.stop();
  statusLine.trim();
  reply.trim();

  if (statusLine.indexOf(" 200") < 0) {
    Serial.print("TalkBack answered: ");
    Serial.print(statusLine.length() ? statusLine : String("nothing"));
    Serial.print(" ");
    Serial.println(reply);
    return "?";
  }
  return reply;
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {
    // wait up to 3 seconds for the Serial Monitor, then carry on without it
  }
  pinMode(LED_BUILTIN, OUTPUT);
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("No Wi-Fi module found. Check the board you selected.");
    while (true) {
    }
  }
}

void loop() {
  connectWiFi();

  String command = executeNextCommand();
  if (command == "LED_ON") {
    digitalWrite(LED_BUILTIN, HIGH);
    Serial.println("LED_ON: the LED is on.");
  } else if (command == "LED_OFF") {
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("LED_OFF: the LED is off.");
  } else if (command == "") {
    Serial.println("No commands in the queue.");
  } else if (command != "?") {
    Serial.print("Unknown command: ");
    Serial.println(command);
  }

  delay(CHECK_EVERY_MS);
}
