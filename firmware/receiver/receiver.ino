#include <rc_switch.h>
#include <EEPROM.h>
#include "pair_protocol.h"

constexpr uint8_t rx_pin = D2;
constexpr uint8_t relay_pin = D5;
constexpr uint8_t pair_pin = D7;
constexpr uint8_t relay_on = HIGH;
constexpr uint8_t relay_off = LOW;

const uint16_t state_magic = 0x5258;
const unsigned long debounce_ms = 500;

rc_switch rx;
pair_keys keys;
uint16_t last_counter;
bool learn_mode;
bool relay_state;
unsigned long last_toggle_ms;

void load_state() {
  EEPROM.begin(8);
  uint16_t magic = 0;
  EEPROM.get(0, magic);
  learn_mode = magic != state_magic;
  last_counter = 0;
  if (!learn_mode) {
    EEPROM.get(2, last_counter);
    last_counter &= pair_counter_mask;
  }
}

void save_state() {
  EEPROM.put(0, state_magic);
  EEPROM.put(2, last_counter);
  EEPROM.commit();
}

void reset_pairing() {
  EEPROM.put(0, (uint16_t)0xFFFF);
  EEPROM.commit();
  last_counter = 0;
  learn_mode = true;
}

void set_relay(bool state) {
  relay_state = state;
  digitalWrite(relay_pin, relay_state ? relay_on : relay_off);
}

void setup() {
  pinMode(relay_pin, OUTPUT);
  digitalWrite(relay_pin, relay_off);
  pinMode(pair_pin, INPUT_PULLUP);
  Serial.begin(115200);

  load_state();
  if (digitalRead(pair_pin) == LOW) {
    delay(50);
    if (digitalRead(pair_pin) == LOW) {
      reset_pairing();
    }
  }

  rx.enable_receive(digitalPinToInterrupt(rx_pin));
  pair_keys_init(keys);
  last_toggle_ms = millis() - debounce_ms;

  Serial.println(F("433 MHz receiver ready"));
  if (learn_mode) {
    Serial.println(F("pairing: press the remote"));
  }
}

void loop() {
  if (!rx.available()) return;

  const uint32_t code = rx.get_received_value();
  const unsigned int bits = rx.get_received_bitlength();
  rx.reset_available();

  uint16_t counter = 0;
  if (bits != 32 || !pair_decrypt(keys, code, counter)) return;
  if (!pair_counter_is_new(counter, last_counter, learn_mode)) return;

  const bool was_learning = learn_mode;
  const bool should_toggle = millis() - last_toggle_ms >= debounce_ms;
  last_counter = counter;
  learn_mode = false;
  save_state();

  if (!should_toggle) return;
  set_relay(!relay_state);
  last_toggle_ms = millis();
  if (was_learning) Serial.println(F("paired"));
  Serial.println(relay_state ? F("relay on") : F("relay off"));
}
