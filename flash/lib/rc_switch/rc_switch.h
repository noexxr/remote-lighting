#ifndef rc_switch_h
#define rc_switch_h

#if defined(ARDUINO) && ARDUINO >= 100
    #include "Arduino.h"
#elif defined(ENERGIA)
    #include "Energia.h"
#elif defined(RPI)
    #define raspberry_pi

    #include <string.h>
    #include <stdlib.h>
    #include <wiringPi.h>
#elif defined(SPARK)
    #include "application.h"
#else
    #include "WProgram.h"
#endif

#include <stdint.h>

#if defined( __AVR_ATtinyX5__ ) or defined ( __AVR_ATtinyX4__ )
#define rc_switch_disable_receiving
#endif

#define rc_switch_max_changes 67

class rc_switch {

  public:
    rc_switch();

    void switch_on(int n_group_number, int n_switch_number);
    void switch_off(int n_group_number, int n_switch_number);
    void switch_on(const char* s_group, int n_switch_number);
    void switch_off(const char* s_group, int n_switch_number);
    void switch_on(char s_family, int n_group, int n_device);
    void switch_off(char s_family, int n_group, int n_device);
    void switch_on(const char* s_group, const char* s_device);
    void switch_off(const char* s_group, const char* s_device);
    void switch_on(char s_group, int n_device);
    void switch_off(char s_group, int n_device);

    void send_tri_state(const char* s_code_word);
    void send(unsigned long code, unsigned int length);
    void send(const char* s_code_word);

    #if not defined( rc_switch_disable_receiving )
    void enable_receive(int interrupt);
    void enable_receive();
    void disable_receive();
    bool available();
    void reset_available();

    unsigned long get_received_value();
    unsigned int get_received_bitlength();
    unsigned int get_received_delay();
    unsigned int get_received_protocol();
    unsigned int* get_received_rawdata();
    #endif

    void enable_transmit(int n_transmitter_pin);
    void disable_transmit();
    void set_pulse_length(int n_pulse_length);
    void set_repeat_transmit(int n_repeat_transmit);
    #if not defined( rc_switch_disable_receiving )
    void set_receive_tolerance(int n_percent);
    #endif

    struct high_low {
        uint8_t high;
        uint8_t low;
    };

    struct radio_protocol {

        uint16_t pulse_length;

        high_low sync_factor;
        high_low zero;
        high_low one;

        bool inverted_signal;
    };

    void set_protocol(radio_protocol protocol);
    void set_protocol(int n_protocol);
    void set_protocol(int n_protocol, int n_pulse_length);

  private:
    char* get_code_word_a(const char* s_group, const char* s_device, bool b_status);
    char* get_code_word_b(int n_group_number, int n_switch_number, bool b_status);
    char* get_code_word_c(char s_family, int n_group, int n_device, bool b_status);
    char* get_code_word_d(char group, int n_device, bool b_status);
    void transmit(high_low pulses);

    #if not defined( rc_switch_disable_receiving )
    static void handle_interrupt();
    static bool receive_protocol(const int p, unsigned int change_count);
    int n_receiver_interrupt;
    #endif
    int n_transmitter_pin;
    int n_repeat_transmit;

    radio_protocol protocol;

    #if not defined( rc_switch_disable_receiving )
    static int n_receive_tolerance;
    volatile static unsigned long n_received_value;
    volatile static unsigned int n_received_bitlength;
    volatile static unsigned int n_received_delay;
    volatile static unsigned int n_received_protocol;
    const static unsigned int n_separation_limit;

    static unsigned int timings[rc_switch_max_changes];
    #endif

};

#endif
