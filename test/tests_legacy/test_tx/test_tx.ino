#include <RCSwitch.h>

RCSwitch tx = RCSwitch();

#define TX_PIN D1
#define ID 0xAB

const unsigned int send_gap_ms = 50;

uint16_t seq = 0;

void setup() {
  pinMode(TX_PIN, OUTPUT);
  tx.enableTransmit(TX_PIN);
  tx.setProtocol(1);
  tx.setRepeatTransmit(3);

  Serial.begin(115200);
  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.println(F("TX: D1 (GPIO5)  |  ID: 0xAB  |  period: ~100 ms  |  repeats: 3"));
}

void loop() {
  tx.send(((unsigned long)ID << 16) | seq, 24);
  seq++;
  delay(send_gap_ms);
}
