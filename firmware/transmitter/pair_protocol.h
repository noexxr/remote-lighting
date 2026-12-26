#pragma once

#include <stdint.h>
#include "pair_config.h"

#ifndef pair_key
#error "pair_key is not defined in pair_config.h"
#endif

static const uint8_t pair_rounds = 22;
static const uint16_t pair_counter_mask = 0x0FFF;
static const uint16_t pair_counter_limit = 0x0800;
static const uint64_t pair_test_key = pair_key ^ 0x9E3779B97F4A7C15ULL;

struct pair_keys {
  uint16_t round[22];
};

static inline uint16_t pair_rotl16(uint16_t value, uint8_t shift) {
  return (uint16_t)((value << shift) | (value >> (16 - shift)));
}

static inline uint16_t pair_rotr16(uint16_t value, uint8_t shift) {
  return (uint16_t)((value >> shift) | (value << (16 - shift)));
}

inline void pair_format_key(uint64_t key_value, char out[17]) {
  static const char hex_digits[] = "0123456789ABCDEF";
  for (int8_t i = 15; i >= 0; i--) {
    out[i] = hex_digits[key_value & 0x0F];
    key_value >>= 4;
  }
  out[16] = '\0';
}

inline void pair_keys_init(pair_keys &keys, uint64_t key_value) {
  uint16_t k[23];
  uint16_t l[25];

  k[0] = (uint16_t)(key_value & 0xFFFF);
  l[0] = (uint16_t)((key_value >> 16) & 0xFFFF);
  l[1] = (uint16_t)((key_value >> 32) & 0xFFFF);
  l[2] = (uint16_t)((key_value >> 48) & 0xFFFF);

  for (uint8_t i = 0; i < pair_rounds; i++) {
    l[i + 3] = (uint16_t)((pair_rotr16(l[i], 7) + k[i]) ^ (uint16_t)i);
    k[i + 1] = pair_rotl16(k[i], 2) ^ l[i + 3];
  }

  for (uint8_t i = 0; i < pair_rounds; i++) {
    keys.round[i] = k[i];
  }
}

inline void pair_keys_init(pair_keys &keys) {
  pair_keys_init(keys, pair_key);
}

inline uint32_t pair_encrypt_block(const pair_keys &keys, uint32_t block) {
  uint16_t x = (uint16_t)(block >> 16);
  uint16_t y = (uint16_t)(block & 0xFFFF);

  for (uint8_t i = 0; i < pair_rounds; i++) {
    x = (uint16_t)((pair_rotr16(x, 7) + y) ^ keys.round[i]);
    y = pair_rotl16(y, 2) ^ x;
  }

  return ((uint32_t)x << 16) | y;
}

inline uint32_t pair_decrypt_block(const pair_keys &keys, uint32_t block) {
  uint16_t x = (uint16_t)(block >> 16);
  uint16_t y = (uint16_t)(block & 0xFFFF);

  for (int8_t i = pair_rounds - 1; i >= 0; i--) {
    y = pair_rotr16((uint16_t)(y ^ x), 2);
    x = pair_rotl16((uint16_t)((x ^ keys.round[i]) - y), 7);
  }

  return ((uint32_t)x << 16) | y;
}

inline uint32_t pair_encrypt(const pair_keys &keys, uint16_t counter) {
  return pair_encrypt_block(keys, (uint32_t)(counter & pair_counter_mask) << 16);
}

inline bool pair_decrypt(const pair_keys &keys, uint32_t code, uint16_t &counter) {
  uint32_t block = pair_decrypt_block(keys, code);
  uint16_t x = (uint16_t)(block >> 16);
  uint16_t y = (uint16_t)(block & 0xFFFF);

  if (y != 0 || (x & 0xF000) != 0) {
    return false;
  }

  counter = x;
  return true;
}

inline bool pair_counter_is_new(uint16_t counter, uint16_t last_counter, bool learn_mode) {
  if (learn_mode) {
    return true;
  }

  uint16_t step = (counter - last_counter) & pair_counter_mask;
  return step > 0 && step < pair_counter_limit;
}
