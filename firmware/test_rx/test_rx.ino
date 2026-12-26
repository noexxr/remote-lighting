#include <rc_switch.h>
#include "pair_protocol.h"

constexpr uint8_t rx_pin = D2;

const uint16_t packets_total = 600;
const unsigned long packet_timeout_ms = 5000;

uint32_t recv_count;
uint32_t lost_count;
uint16_t last_seq;
bool finished;
unsigned long last_packet_ms;

rc_switch rx;
pair_keys keys;

void finish_test() {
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
  rx.enable_receive(digitalPinToInterrupt(rx_pin));
  pair_keys_init(keys, pair_test_key);

  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.print(F("RX: D2 (GPIO4)  |  pair: "));
  Serial.print(F(pair_name));
  Serial.println(F("  |  packets: 600  |  timeout: 5 s"));
}

void read_packet() {
  if (!rx.available()) return;

  const uint32_t code = rx.get_received_value();
  const unsigned int bits = rx.get_received_bitlength();
  rx.reset_available();
  if (finished) return;

  uint16_t seq = 0;
  if (bits != 32 || !pair_decrypt(keys, code, seq)) return;

  last_packet_ms = millis();
  if (recv_count == 0) {
    last_seq = seq;
    recv_count = 1;
    Serial.println(F("Got first packet"));
    return;
  }

  const uint16_t step = (seq - last_seq) & pair_counter_mask;
  if (step == 0 || step >= pair_counter_limit) return;
  lost_count += step - 1;
  recv_count++;
  last_seq = seq;
}

void loop() {
  read_packet();
  if (finished || recv_count == 0) return;

  const bool window_done = recv_count + lost_count >= packets_total;
  const bool link_lost = millis() - last_packet_ms >= packet_timeout_ms;
  if (window_done || link_lost) finish_test();
}
