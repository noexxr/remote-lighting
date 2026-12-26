#include <rc_switch.h>

rc_switch tx;

constexpr uint8_t tx_pin = D1;
constexpr uint8_t device_id = 0xAB;

const unsigned int send_gap_ms = 50;

uint16_t seq = 0;

void setup() {
  pinMode(tx_pin, OUTPUT);
  tx.enable_transmit(tx_pin);
  tx.set_protocol(1);
  tx.set_repeat_transmit(3);

  Serial.begin(115200);
  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.println(F("TX: D1 (GPIO5)  |  ID: 0xAB  |  period: ~100 ms  |  repeats: 3"));
}

void loop() {
  tx.send(((unsigned long)device_id << 16) | seq, 24);
  seq++;
  delay(send_gap_ms);
}
