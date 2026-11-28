#include <RCSwitch.h>

RCSwitch rx = RCSwitch();

#define RX_PIN D2
#define ID 0xAB

const uint16_t packets_total = 600;
const unsigned long packet_timeout_ms = 5000;

uint32_t recv_count;
uint32_t lost_count;
uint16_t last_seq;
bool running;
bool finished;
unsigned long last_packet_ms;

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

  Serial.println(F("433 MHz link test  |  ESP8266 @ 115200"));
  Serial.println(F("RX: D2 (GPIO4)  |  ID: 0xAB  |  packets: 600  |  window: 60 s"));
}

void loop() {
  if (rx.available()) {
    unsigned long code = rx.getReceivedValue();
    unsigned int bits = rx.getReceivedBitlength();
    rx.resetAvailable();

    if (bits == 24 && (code >> 16) == ID) {
      uint16_t seq = code & 0xFFFF;

      if (!running && !finished) {
        running = true;
        last_seq = seq;
        recv_count = 1;
        lost_count = 0;
        last_packet_ms = millis();
        Serial.println(F("Got first packet"));
      } else if (running) {
        int16_t seq_delta = (int16_t)(seq - last_seq);
        if (seq_delta > 0) {
          lost_count += seq_delta - 1;
          recv_count++;
          last_seq = seq;
        }
        last_packet_ms = millis();
      }
    }
  }

  if (running) {
    bool window_done = recv_count + lost_count >= packets_total;
    bool link_lost = millis() - last_packet_ms >= packet_timeout_ms;
    if (window_done || link_lost) finish_test();
  }
}
