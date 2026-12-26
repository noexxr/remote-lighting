#include <rc_switch.h>
#include <EEPROM.h>
#include "pair_protocol.h"

constexpr uint8_t tx_pin = D7;
constexpr uint8_t button_pin = D5;
constexpr uint16_t counter_magic = 0x5458;
constexpr uint32_t debounce_ms = 35;
static_assert(tx_pin == 13 && button_pin == 14, "Select WeMos D1 mini");

rc_switch radio;
pair_keys keys;
uint16_t counter = 0;
int idle_level, stable_level, sample_level;
uint32_t changed_at;

void send_press() {
  const uint16_t next = (counter + 1) & pair_counter_mask;
  EEPROM.put(0, counter_magic);
  EEPROM.put(2, next);
  if (!EEPROM.commit()) {
    Serial.println(F("EEPROM error: no transmission"));
    return;
  }
  counter = next;
  radio.send(pair_encrypt(keys, counter), 32);
  Serial.println(F("TX sent"));
}

void sample_button() {
  const int level = digitalRead(button_pin);
  if (level == sample_level) return;
  sample_level = level;
  changed_at = millis();
}

void setup() {
  digitalWrite(tx_pin, LOW);
  pinMode(tx_pin, OUTPUT);
  pinMode(button_pin, INPUT_PULLUP);
  Serial.begin(115200);
  EEPROM.begin(8);
  uint16_t magic = 0;
  EEPROM.get(0, magic);
  if (magic == counter_magic) {
    EEPROM.get(2, counter);
    counter &= pair_counter_mask;
  }
  pair_keys_init(keys);
  radio.enable_transmit(tx_pin);
  radio.set_protocol(1);
  radio.set_pulse_length(350);
  radio.set_repeat_transmit(6);

  sample_level = digitalRead(button_pin);
  changed_at = millis();
  while (millis() - changed_at < 150) {
    delay(2);
    sample_button();
  }
  idle_level = stable_level = sample_level;
  Serial.print(F("TX ready D7 GPIO13, button D5 GPIO14, idle="));
  Serial.println(idle_level);
}

void loop() {
  sample_button();
  if (sample_level != stable_level && millis() - changed_at >= debounce_ms) {
    stable_level = sample_level;
    if (stable_level != idle_level) send_press();
  }
  delay(2);
}
