#include <RCSwitch.h>
#include "pair_protocol.h"

#define RX_PIN D2

const uint16_t packets_total = 600;
const unsigned long packet_timeout_ms = 5000;

uint32_t recv_count;
uint32_t lost_count;
uint16_t last_seq;
bool running;
bool finished;
unsigned long last_packet_ms;

RCSwitch rx;
pair_keys keys;

void finish_test() {
  running = false;
  finished = true;

  uint32_t missing = recv_count < packets_total ? packets_total - recv_count : 0;
  float loss = 100.0f * missing / packets_total;

  Serial.println(F("Time ended"));
  Serial.print(F("rx="));
  Serial.print(recv_count);
  Serial.print('/');
  Serial.print(packets_total);
  Serial.print(F("  loss="));
  Serial.print(loss, 2);
  Serial.println('%');
}

void setup() {
  Serial.begin(115200);
  rx.enableReceive(digitalPinToInterrupt(RX_PIN));
  pair_keys_init(keys, pair_test_key);

  char pair_text[17];
  char test_text[17];
  pair_format_key(PAIR_KEY, pair_text);
  pair_format_key(pair_test_key, test_text);

  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.print(F("RX: D2 (GPIO4)  |  pair: "));
  Serial.print(F(PAIR_NAME));
  Serial.print(F("  |  key: "));
  Serial.print(pair_text);
  Serial.print(F("  |  test: "));
  Serial.print(test_text);
  Serial.println(F("  |  packets: 600  |  window: 60 s"));
}

void loop() {
  if (rx.available()) {
    unsigned long code = rx.getReceivedValue();
    unsigned int bits = rx.getReceivedBitlength();
    rx.resetAvailable();

    if (bits == 32) {
      uint16_t seq = 0;
      if (pair_decrypt(keys, code, seq)) {
        if (!running && !finished) {
          running = true;
          last_seq = seq;
          recv_count = 1;
          lost_count = 0;
          last_packet_ms = millis();
          Serial.println(F("Got first packet"));
        } else if (running) {
          uint16_t step = (seq - last_seq) & pair_counter_mask;
          if (step > 0 && step < pair_counter_limit) {
            lost_count += step - 1;
            recv_count++;
            last_seq = seq;
          }
          last_packet_ms = millis();
        }
      }
    }
  }

  if (running) {
    bool window_done = recv_count + lost_count >= packets_total;
    bool link_lost = millis() - last_packet_ms >= packet_timeout_ms;
    if (window_done || link_lost) finish_test();
  }
}
