#include <rc_switch.h>
#include "pair_protocol.h"

constexpr uint8_t tx_pin = D7;

const unsigned int send_gap_ms = 33;

rc_switch tx;
pair_keys keys;
uint16_t seq = 0;

void setup() {
  pinMode(tx_pin, OUTPUT);
  tx.enable_transmit(tx_pin);
  tx.set_protocol(1);
  tx.set_pulse_length(350);
  tx.set_repeat_transmit(3);
  pair_keys_init(keys, pair_test_key);

  Serial.begin(115200);
  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.print(F("TX: D7 (GPIO13)  |  pair: "));
  Serial.println(F(pair_name));
}

void loop() {
  tx.send(pair_encrypt(keys, seq), 32);
  seq = (seq + 1) & pair_counter_mask;
  delay(send_gap_ms);
}
