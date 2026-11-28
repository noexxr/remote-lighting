#include <RCSwitch.h>
#include "pair_protocol.h"

#define TX_PIN D1

const unsigned int send_gap_ms = 33;

RCSwitch tx;
pair_keys keys;
uint16_t seq = 0;

void setup() {
  pinMode(TX_PIN, OUTPUT);
  tx.enableTransmit(TX_PIN);
  tx.setProtocol(1);
  tx.setPulseLength(350);
  tx.setRepeatTransmit(3);
  pair_keys_init(keys, pair_test_key);

  Serial.begin(115200);
  char pair_text[17];
  char test_text[17];
  pair_format_key(PAIR_KEY, pair_text);
  pair_format_key(pair_test_key, test_text);

  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.print(F("TX: D1 (GPIO5)  |  pair: "));
  Serial.print(F(PAIR_NAME));
  Serial.print(F("  |  key: "));
  Serial.print(pair_text);
  Serial.print(F("  |  test: "));
  Serial.println(test_text);
}

void loop() {
  tx.send(pair_encrypt(keys, seq), 32);
  seq = (seq + 1) & pair_counter_mask;
  delay(send_gap_ms);
}
