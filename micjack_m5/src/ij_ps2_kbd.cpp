#include "ij_ps2_kbd.h"

static int g_clk_pin = -1;
static int g_data_pin = -1;
static bool g_kbd_mode = false;
static bool g_kbd_active = false;

static const uint8_t kIjKeyMap[2][272] = {
  {
    0,0,0,0,0,0,0,0,1,1,1,0,0,1,0,1, 0,3,3,3,3,0,0,3,0,0,0,1,3,3,3,3,  // 0x00 - 0x1F
    1,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,  // 0x20 - 0x3F
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,  // 0x40 - 0x5F
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,  // 0x60 - 0x7F
    5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5, 5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,  // 0x80 - 0x9F
    6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6, 0,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,  // 0xA0 - 0xBF
    6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6,6,6,6,6,6,6,0,0,  // 0xC0 - 0xDF
    4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4, 4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,  // 0xE0 - 0xFF
    0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0                                    // Function keys
  },
  {
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x66,0x0D,0x5A,0x00,0x00,0x5A,0x00,0x13,
    0x00,0x70,0x6C,0x7D,0x7A,0x00,0x00,0x69,0x00,0x00,0x00,0x76,0x6B,0x74,0x75,0x72,
    0x29,0x16,0x1E,0x26,0x25,0x2E,0x36,0x3D,0x3E,0x46,0x52,0x4C,0x41,0x4E,0x49,0x4A,
    0x45,0x16,0x1E,0x26,0x25,0x2E,0x36,0x3D,0x3E,0x46,0x52,0x4C,0x41,0x4E,0x49,0x4A,
    0x54,0x1C,0x32,0x21,0x23,0x24,0x2B,0x34,0x33,0x43,0x3B,0x42,0x4B,0x3A,0x31,0x44,
    0x4D,0x15,0x2D,0x1B,0x2C,0x3C,0x2A,0x1D,0x22,0x35,0x1A,0x5B,0x6A,0x5D,0x55,0x51,
    0x54,0x1C,0x32,0x21,0x23,0x24,0x2B,0x34,0x33,0x43,0x3B,0x42,0x4B,0x3A,0x31,0x44,
    0x4D,0x15,0x2D,0x1B,0x2C,0x3C,0x2A,0x1D,0x22,0x35,0x1A,0x5B,0x6A,0x5D,0x55,0x00,
    0x45,0x16,0x1E,0x26,0x25,0x2E,0x36,0x3D,0x3E,0x46,0x1C,0x32,0x21,0x23,0x24,0x2B,
    0x34,0x33,0x43,0x3B,0x42,0x4B,0x3A,0x31,0x44,0x4D,0x15,0x2D,0x1B,0x2C,0x3C,0x2A,
    0x6A,0x49,0x5B,0x5D,0x41,0x4A,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x45,0x16,0x1E,0x26,0x25,0x2E,0x36,0x3D,0x3E,0x46,0x1C,0x32,0x21,0x23,0x24,0x2B,
    0x34,0x33,0x43,0x3B,0x42,0x4B,0x3A,0x31,0x44,0x4D,0x15,0x2D,0x1B,0x2C,0x3C,0x2A,
    0x00,0x05,0x06,0x04,0x0C,0x03,0x0B,0x83,0x0A,0x01,0x09,0x78,0x07,0x00,0x00,0x00,
  }
};

static inline void go_hi(int pin) {
  pinMode(pin, INPUT_PULLUP);
}

static inline void go_lo(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
}

static int ps2_write(uint8_t data) {
  if (g_clk_pin < 0 || g_data_pin < 0) return -1;
  uint32_t t0 = millis();
  while (digitalRead(g_clk_pin) == LOW) {
    if (millis() - t0 > 50) return -1;
  }
  uint8_t parity = 1;
  go_lo(g_data_pin);
  delayMicroseconds(40);
  go_lo(g_clk_pin);
  delayMicroseconds(40);
  go_hi(g_clk_pin);
  delayMicroseconds(20);

  for (int i = 0; i < 8; i++) {
    if (data & 0x01) go_hi(g_data_pin);
    else go_lo(g_data_pin);
    delayMicroseconds(20);
    go_lo(g_clk_pin);
    delayMicroseconds(40);
    go_hi(g_clk_pin);
    delayMicroseconds(20);
    parity ^= (data & 0x01);
    data >>= 1;
  }
  if (parity) go_hi(g_data_pin);
  else go_lo(g_data_pin);
  delayMicroseconds(20);
  go_lo(g_clk_pin);
  delayMicroseconds(40);
  go_hi(g_clk_pin);
  delayMicroseconds(20);

  go_hi(g_data_pin);
  delayMicroseconds(20);
  go_lo(g_clk_pin);
  delayMicroseconds(40);
  go_hi(g_clk_pin);
  delayMicroseconds(40);
  return 0;
}

static int ps2_read(uint8_t* val) {
  if (g_clk_pin < 0 || g_data_pin < 0) return -1;
  if (digitalRead(g_clk_pin) != HIGH || digitalRead(g_data_pin) != LOW) {
    return -1;
  }
  uint8_t data = 0;
  uint8_t bit_mask = 1;
  uint32_t t0 = millis();
  while (digitalRead(g_data_pin) == LOW) {
    if (millis() - t0 > 20) return -1;
  }
  delayMicroseconds(20);
  for (int i = 0; i < 8; i++) {
    go_lo(g_clk_pin);
    delayMicroseconds(40);
    go_hi(g_clk_pin);
    delayMicroseconds(20);
    if (digitalRead(g_data_pin)) data |= bit_mask;
    bit_mask <<= 1;
    delayMicroseconds(20);
  }
  // parity + stop
  for (int i = 0; i < 2; i++) {
    go_lo(g_clk_pin);
    delayMicroseconds(40);
    go_hi(g_clk_pin);
    delayMicroseconds(40);
  }
  // ack bit
  go_lo(g_data_pin);
  delayMicroseconds(20);
  go_lo(g_clk_pin);
  delayMicroseconds(40);
  go_hi(g_clk_pin);
  delayMicroseconds(20);
  go_hi(g_data_pin);
  *val = data;
  return 0;
}

static void ps2_ack(void) {
  ps2_write(0xFA);
}

static void ps2_break(uint8_t c) {
  ps2_write(0xF0);
  ps2_write(c);
}

void ij_ps2_init(int clk_pin, int data_pin) {
  g_clk_pin = clk_pin;
  g_data_pin = data_pin;
  g_kbd_active = false;
  if (g_clk_pin >= 0 && g_data_pin >= 0 && g_kbd_mode) {
    go_hi(g_clk_pin);
    go_hi(g_data_pin);
  }
}

void ij_ps2_set_mode(bool enabled) {
  g_kbd_mode = enabled;
  g_kbd_active = false;
  if (g_clk_pin >= 0 && g_data_pin >= 0) {
    if (enabled) {
      go_hi(g_clk_pin);
      go_hi(g_data_pin);
    } else {
      pinMode(g_clk_pin, INPUT);
      pinMode(g_data_pin, INPUT);
    }
  }
}

bool ij_ps2_get_mode(void) { return g_kbd_mode; }
bool ij_ps2_is_active(void) { return g_kbd_active; }
void ij_ps2_reset_active(void) { g_kbd_active = false; }

void ij_ps2_poll(void) {
  if (!g_kbd_mode || g_clk_pin < 0 || g_data_pin < 0) return;
  uint8_t cmd = 0;
  if (ps2_read(&cmd) != 0) return;
  uint8_t dummy = 0;
  switch (cmd) {
    case 0xFF: // Reset
      ps2_ack();
      delay(5);
      ps2_write(0xAA);
      g_kbd_active = true;
      break;
    case 0xFE: // Resend
      ps2_ack();
      break;
    case 0xF6: // Set default
    case 0xF5: // Disable
    case 0xF4: // Enable
      ps2_ack();
      g_kbd_active = true;
      break;
    case 0xF3: // Typematic rate
    case 0xF0: // Scan code set
    case 0xED: // Set LEDs
      ps2_ack();
      delay(2);
      ps2_read(&dummy);
      ps2_ack();
      break;
    case 0xF2: // Read ID
      ps2_ack();
      ps2_write(0xAB);
      ps2_write(0x83);
      g_kbd_active = true;
      break;
    case 0xEE: // Echo
      ps2_write(0xEE);
      break;
    default:
      ps2_ack();
      break;
  }
}

bool ij_ps2_send_char(uint8_t ch) {
  if (!g_kbd_mode || !g_kbd_active || g_clk_pin < 0 || g_data_pin < 0) return false;
  uint8_t t = kIjKeyMap[0][ch];
  uint8_t c = kIjKeyMap[1][ch];
  if (t == 0 || t == 6 || c == 0) return false;
  if (t == 4 || t == 5) ps2_write(0x11);
  if (t == 2 || t == 5) ps2_write(0x12);
  if (t == 3) ps2_write(0xE0);
  ps2_write(c);
  delay(1);
  if (t == 3) ps2_write(0xE0);
  ps2_break(c);
  if (t == 2 || t == 5) ps2_break(0x12);
  if (t == 4 || t == 5) ps2_break(0x11);
  return true;
}
