#include "rc_switch.h"

#ifdef raspberry_pi

    #define PROGMEM
    #define memcpy_P(dest, src, num) memcpy((dest), (src), (num))
#endif

#if defined(ESP8266)

    #define receive_attr ICACHE_RAM_ATTR
    #define var_isr_attr
#elif defined(ESP32)
    #define receive_attr IRAM_ATTR
    #define var_isr_attr DRAM_ATTR
#else
    #define receive_attr
    #define var_isr_attr
#endif

#if defined(ESP8266) || defined(ESP32)
static const var_isr_attr rc_switch::radio_protocol proto[] = {
#else
static const rc_switch::radio_protocol PROGMEM proto[] = {
#endif
  { 350, {  1, 31 }, {  1,  3 }, {  3,  1 }, false },
  { 650, {  1, 10 }, {  1,  2 }, {  2,  1 }, false },
  { 100, { 30, 71 }, {  4, 11 }, {  9,  6 }, false },
  { 380, {  1,  6 }, {  1,  3 }, {  3,  1 }, false },
  { 500, {  6, 14 }, {  1,  2 }, {  2,  1 }, false },
  { 450, { 23,  1 }, {  1,  2 }, {  2,  1 }, true },
  { 150, {  2, 62 }, {  1,  6 }, {  6,  1 }, false },
  { 200, {  3, 130}, {  7, 16 }, {  3,  16}, false},
  { 200, { 130, 7 }, {  16, 7 }, { 16,  3 }, true},
  { 365, { 18,  1 }, {  3,  1 }, {  1,  3 }, true },
  { 270, { 36,  1 }, {  1,  2 }, {  2,  1 }, true },
  { 320, { 36,  1 }, {  1,  2 }, {  2,  1 }, true }
};

enum {
   num_proto = sizeof(proto) / sizeof(proto[0])
};

#if not defined( rc_switch_disable_receiving )
volatile unsigned long rc_switch::n_received_value = 0;
volatile unsigned int rc_switch::n_received_bitlength = 0;
volatile unsigned int rc_switch::n_received_delay = 0;
volatile unsigned int rc_switch::n_received_protocol = 0;
int rc_switch::n_receive_tolerance = 60;
const unsigned int var_isr_attr rc_switch::n_separation_limit = 4300;

unsigned int rc_switch::timings[rc_switch_max_changes];
#endif

rc_switch::rc_switch() {
  this->n_transmitter_pin = -1;
  this->set_repeat_transmit(10);
  this->set_protocol(1);
  #if not defined( rc_switch_disable_receiving )
  this->n_receiver_interrupt = -1;
  this->set_receive_tolerance(60);
  rc_switch::n_received_value = 0;
  #endif
}

void rc_switch::set_protocol(radio_protocol protocol) {
  this->protocol = protocol;
}

void rc_switch::set_protocol(int n_protocol) {
  if (n_protocol < 1 || n_protocol > num_proto) {
    n_protocol = 1;
  }
#if defined(ESP8266) || defined(ESP32)
  this->protocol = proto[n_protocol-1];
#else
  memcpy_P(&this->protocol, &proto[n_protocol-1], sizeof(radio_protocol));
#endif
}

void rc_switch::set_protocol(int n_protocol, int n_pulse_length) {
  set_protocol(n_protocol);
  this->set_pulse_length(n_pulse_length);
}

void rc_switch::set_pulse_length(int n_pulse_length) {
  this->protocol.pulse_length = n_pulse_length;
}

void rc_switch::set_repeat_transmit(int n_repeat_transmit) {
  this->n_repeat_transmit = n_repeat_transmit;
}

#if not defined( rc_switch_disable_receiving )
void rc_switch::set_receive_tolerance(int n_percent) {
  rc_switch::n_receive_tolerance = n_percent;
}
#endif

void rc_switch::enable_transmit(int n_transmitter_pin) {
  this->n_transmitter_pin = n_transmitter_pin;
  pinMode(this->n_transmitter_pin, OUTPUT);
}

void rc_switch::disable_transmit() {
  this->n_transmitter_pin = -1;
}

void rc_switch::switch_on(char s_group, int n_device) {
  this->send_tri_state( this->get_code_word_d(s_group, n_device, true) );
}

void rc_switch::switch_off(char s_group, int n_device) {
  this->send_tri_state( this->get_code_word_d(s_group, n_device, false) );
}

void rc_switch::switch_on(char s_family, int n_group, int n_device) {
  this->send_tri_state( this->get_code_word_c(s_family, n_group, n_device, true) );
}

void rc_switch::switch_off(char s_family, int n_group, int n_device) {
  this->send_tri_state( this->get_code_word_c(s_family, n_group, n_device, false) );
}

void rc_switch::switch_on(int n_address_code, int n_channel_code) {
  this->send_tri_state( this->get_code_word_b(n_address_code, n_channel_code, true) );
}

void rc_switch::switch_off(int n_address_code, int n_channel_code) {
  this->send_tri_state( this->get_code_word_b(n_address_code, n_channel_code, false) );
}

void rc_switch::switch_on(const char* s_group, int n_channel) {
  const char* code[6] = { "00000", "10000", "01000", "00100", "00010", "00001" };
  this->switch_on(s_group, code[n_channel]);
}

void rc_switch::switch_off(const char* s_group, int n_channel) {
  const char* code[6] = { "00000", "10000", "01000", "00100", "00010", "00001" };
  this->switch_off(s_group, code[n_channel]);
}

void rc_switch::switch_on(const char* s_group, const char* s_device) {
  this->send_tri_state( this->get_code_word_a(s_group, s_device, true) );
}

void rc_switch::switch_off(const char* s_group, const char* s_device) {
  this->send_tri_state( this->get_code_word_a(s_group, s_device, false) );
}

char* rc_switch::get_code_word_a(const char* s_group, const char* s_device, bool b_status) {
  static char s_return[13];
  int n_return_pos = 0;

  for (int i = 0; i < 5; i++) {
    s_return[n_return_pos++] = (s_group[i] == '0') ? 'F' : '0';
  }

  for (int i = 0; i < 5; i++) {
    s_return[n_return_pos++] = (s_device[i] == '0') ? 'F' : '0';
  }

  s_return[n_return_pos++] = b_status ? '0' : 'F';
  s_return[n_return_pos++] = b_status ? 'F' : '0';

  s_return[n_return_pos] = '\0';
  return s_return;
}

char* rc_switch::get_code_word_b(int n_address_code, int n_channel_code, bool b_status) {
  static char s_return[13];
  int n_return_pos = 0;

  if (n_address_code < 1 || n_address_code > 4 || n_channel_code < 1 || n_channel_code > 4) {
    return 0;
  }

  for (int i = 1; i <= 4; i++) {
    s_return[n_return_pos++] = (n_address_code == i) ? '0' : 'F';
  }

  for (int i = 1; i <= 4; i++) {
    s_return[n_return_pos++] = (n_channel_code == i) ? '0' : 'F';
  }

  s_return[n_return_pos++] = 'F';
  s_return[n_return_pos++] = 'F';
  s_return[n_return_pos++] = 'F';

  s_return[n_return_pos++] = b_status ? 'F' : '0';

  s_return[n_return_pos] = '\0';
  return s_return;
}

char* rc_switch::get_code_word_c(char s_family, int n_group, int n_device, bool b_status) {
  static char s_return[13];
  int n_return_pos = 0;

  int n_family = (int)s_family - 'a';
  if ( n_family < 0 || n_family > 15 || n_group < 1 || n_group > 4 || n_device < 1 || n_device > 4) {
    return 0;
  }

  s_return[n_return_pos++] = (n_family & 1) ? 'F' : '0';
  s_return[n_return_pos++] = (n_family & 2) ? 'F' : '0';
  s_return[n_return_pos++] = (n_family & 4) ? 'F' : '0';
  s_return[n_return_pos++] = (n_family & 8) ? 'F' : '0';

  s_return[n_return_pos++] = ((n_device-1) & 1) ? 'F' : '0';
  s_return[n_return_pos++] = ((n_device-1) & 2) ? 'F' : '0';
  s_return[n_return_pos++] = ((n_group-1) & 1) ? 'F' : '0';
  s_return[n_return_pos++] = ((n_group-1) & 2) ? 'F' : '0';

  s_return[n_return_pos++] = '0';
  s_return[n_return_pos++] = 'F';
  s_return[n_return_pos++] = 'F';
  s_return[n_return_pos++] = b_status ? 'F' : '0';

  s_return[n_return_pos] = '\0';
  return s_return;
}

char* rc_switch::get_code_word_d(char s_group, int n_device, bool b_status) {
  static char s_return[13];
  int n_return_pos = 0;

  int n_group = (s_group >= 'a') ? (int)s_group - 'a' : (int)s_group - 'A';
  if ( n_group < 0 || n_group > 3 || n_device < 1 || n_device > 3) {
    return 0;
  }

  for (int i = 0; i < 4; i++) {
    s_return[n_return_pos++] = (n_group == i) ? '1' : 'F';
  }

  for (int i = 1; i <= 3; i++) {
    s_return[n_return_pos++] = (n_device == i) ? '1' : 'F';
  }

  s_return[n_return_pos++] = '0';
  s_return[n_return_pos++] = '0';
  s_return[n_return_pos++] = '0';

  s_return[n_return_pos++] = b_status ? '1' : '0';
  s_return[n_return_pos++] = b_status ? '0' : '1';

  s_return[n_return_pos] = '\0';
  return s_return;
}

void rc_switch::send_tri_state(const char* s_code_word) {

  unsigned long code = 0;
  unsigned int length = 0;
  for (const char* p = s_code_word; *p; p++) {
    code <<= 2L;
    switch (*p) {
      case '0':

        break;
      case 'F':

        code |= 1L;
        break;
      case '1':

        code |= 3L;
        break;
    }
    length += 2;
  }
  this->send(code, length);
}

void rc_switch::send(const char* s_code_word) {

  unsigned long code = 0;
  unsigned int length = 0;
  for (const char* p = s_code_word; *p; p++) {
    code <<= 1L;
    if (*p != '0')
      code |= 1L;
    length++;
  }
  this->send(code, length);
}

void rc_switch::send(unsigned long code, unsigned int length) {
  if (this->n_transmitter_pin == -1)
    return;

#if not defined( rc_switch_disable_receiving )

  int n_receiver_interrupt_backup = n_receiver_interrupt;
  if (n_receiver_interrupt_backup != -1) {
    this->disable_receive();
  }
#endif

  for (int n_repeat = 0; n_repeat < n_repeat_transmit; n_repeat++) {
    for (int i = length-1; i >= 0; i--) {
      if (code & (1L << i))
        this->transmit(protocol.one);
      else
        this->transmit(protocol.zero);
    }
    this->transmit(protocol.sync_factor);
  }

  digitalWrite(this->n_transmitter_pin, LOW);

#if not defined( rc_switch_disable_receiving )

  if (n_receiver_interrupt_backup != -1) {
    this->enable_receive(n_receiver_interrupt_backup);
  }
#endif
}

void rc_switch::transmit(high_low pulses) {
  uint8_t first_logic_level = (this->protocol.inverted_signal) ? LOW : HIGH;
  uint8_t second_logic_level = (this->protocol.inverted_signal) ? HIGH : LOW;

  digitalWrite(this->n_transmitter_pin, first_logic_level);
  delayMicroseconds( this->protocol.pulse_length * pulses.high);
  digitalWrite(this->n_transmitter_pin, second_logic_level);
  delayMicroseconds( this->protocol.pulse_length * pulses.low);
}

#if not defined( rc_switch_disable_receiving )

void rc_switch::enable_receive(int interrupt) {
  this->n_receiver_interrupt = interrupt;
  this->enable_receive();
}

void rc_switch::enable_receive() {
  if (this->n_receiver_interrupt != -1) {
    rc_switch::n_received_value = 0;
    rc_switch::n_received_bitlength = 0;
#if defined(raspberry_pi)
    wiringPiISR(this->n_receiver_interrupt, INT_EDGE_BOTH, &handle_interrupt);
#else
    attachInterrupt(this->n_receiver_interrupt, handle_interrupt, CHANGE);
#endif
  }
}

void rc_switch::disable_receive() {
#if not defined(raspberry_pi)
  detachInterrupt(this->n_receiver_interrupt);
#endif
  this->n_receiver_interrupt = -1;
}

bool rc_switch::available() {
  return rc_switch::n_received_value != 0;
}

void rc_switch::reset_available() {
  rc_switch::n_received_value = 0;
}

unsigned long rc_switch::get_received_value() {
  return rc_switch::n_received_value;
}

unsigned int rc_switch::get_received_bitlength() {
  return rc_switch::n_received_bitlength;
}

unsigned int rc_switch::get_received_delay() {
  return rc_switch::n_received_delay;
}

unsigned int rc_switch::get_received_protocol() {
  return rc_switch::n_received_protocol;
}

unsigned int* rc_switch::get_received_rawdata() {
  return rc_switch::timings;
}

static inline unsigned int diff(int A, int B) {
  return abs(A - B);
}

bool receive_attr rc_switch::receive_protocol(const int p, unsigned int change_count) {
#if defined(ESP8266) || defined(ESP32)
    const radio_protocol &pro = proto[p-1];
#else
    radio_protocol pro;
    memcpy_P(&pro, &proto[p-1], sizeof(radio_protocol));
#endif

    unsigned long code = 0;

    const unsigned int sync_length_in_pulses =  ((pro.sync_factor.low) > (pro.sync_factor.high)) ? (pro.sync_factor.low) : (pro.sync_factor.high);
    const unsigned int delay = rc_switch::timings[0] / sync_length_in_pulses;
    const unsigned int delay_tolerance = delay * rc_switch::n_receive_tolerance / 100;

    const unsigned int first_data_timing = (pro.inverted_signal) ? (2) : (1);

    for (unsigned int i = first_data_timing; i < change_count - 1; i += 2) {
        code <<= 1;
        if (diff(rc_switch::timings[i], delay * pro.zero.high) < delay_tolerance &&
            diff(rc_switch::timings[i + 1], delay * pro.zero.low) < delay_tolerance) {

        } else if (diff(rc_switch::timings[i], delay * pro.one.high) < delay_tolerance &&
                   diff(rc_switch::timings[i + 1], delay * pro.one.low) < delay_tolerance) {

            code |= 1;
        } else {

            return false;
        }
    }

    if (change_count > 7) {
        rc_switch::n_received_value = code;
        rc_switch::n_received_bitlength = (change_count - 1) / 2;
        rc_switch::n_received_delay = delay;
        rc_switch::n_received_protocol = p;
        return true;
    }

    return false;
}

void receive_attr rc_switch::handle_interrupt() {

  static unsigned int change_count = 0;
  static unsigned long last_time = 0;
  static unsigned int repeat_count = 0;

  const long time = micros();
  const unsigned int duration = time - last_time;

  if (duration > rc_switch::n_separation_limit) {

    if ((repeat_count==0) || (diff(duration, rc_switch::timings[0]) < 200)) {

      repeat_count++;
      if (repeat_count == 2) {
        for(unsigned int i = 1; i <= num_proto; i++) {
          if (receive_protocol(i, change_count)) {

            break;
          }
        }
        repeat_count = 0;
      }
    }
    change_count = 0;
  }

  if (change_count >= rc_switch_max_changes) {
    change_count = 0;
    repeat_count = 0;
  }

  rc_switch::timings[change_count++] = duration;
  last_time = time;
}
#endif
