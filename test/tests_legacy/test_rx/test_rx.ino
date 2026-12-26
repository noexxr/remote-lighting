#include <rc_switch.h>

rc_switch rx;

constexpr uint8_t rx_pin = D2;
constexpr uint8_t device_id = 0xAB;

const uint16_t packets_total = 600;
const unsigned long packet_timeout_ms = 5000;

uint32_t recv_count;
uint32_t lost_count;
uint16_t last_seq;
bool finished;
unsigned long last_packet_ms;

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

  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.println(F("RX: D2 (GPIO4)  |  ID: 0xAB  |  packets: 600  |  window: 60 s"));
}

void read_packet() {
  if (!rx.available()) return;

  const uint32_t code = rx.get_received_value();
  const unsigned int bits = rx.get_received_bitlength();
  rx.reset_available();
  if (finished) return;

  if (bits != 24 || (code >> 16) != device_id) return;
  const uint16_t seq = code & 0xFFFF;

  last_packet_ms = millis();
  if (recv_count == 0) {
    last_seq = seq;
    recv_count = 1;
    Serial.println(F("Got first packet"));
    return;
  }

  const int16_t step = (int16_t)(seq - last_seq);
  if (step <= 0) return;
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
