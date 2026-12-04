#include <Arduino.h>
#include <Wire.h>
#include "src/board_config.h"
#include "src/ij_micjack.h"
#include "src/ij_ble_kbd.h"
#include "src/ij_ps2_kbd.h"

#if IJ_IS_CARDPUTER
#include <M5Cardputer.h>
#elif IJ_HAS_LCD || defined(IJ_USE_M5_SPEAKER)
#include <M5Unified.h>
#endif

#ifdef IJ_LCD_ROTATION
static int g_disp_rot = IJ_LCD_ROTATION;
#else
static int g_disp_rot = 0;
#endif
static int g_sound_vol = 50;
static int g_qr_mode = 0; // 0=status, 1=Wi-Fi QR, 2=WebKbd QR
static bool g_qr_dirty = false;
static uint32_t g_last_ui_ms = 0;
static String g_last_ui_key = "";

static bool g_btn_prev = false;
static uint32_t g_btn_down_ms = 0;
static bool g_btn_long_handled = false;

static bool g_cardkb_present = false;
static uint32_t g_cardkb_last_ms = 0;
static int g_ij_led_state = -1;

static void apply_ij_led_output(bool on) {
#if IJ_EXT_LED_OUT_PIN >= 0
  digitalWrite(IJ_EXT_LED_OUT_PIN, on ? HIGH : LOW);
#endif
#if IJ_LED_TYPE == IJ_LED_TYPE_GPIO_LOW && IJ_LED_PIN >= 0
  digitalWrite(IJ_LED_PIN, on ? LOW : HIGH);
#elif IJ_LED_TYPE == IJ_LED_TYPE_GPIO_HIGH && IJ_LED_PIN >= 0
  digitalWrite(IJ_LED_PIN, on ? HIGH : LOW);
#elif IJ_LED_TYPE == IJ_LED_TYPE_RGB && IJ_LED_PIN >= 0
  neopixelWrite(IJ_LED_PIN, on ? IJ_LED_BRIGHTNESS : 0, 0, 0);
#endif
}

static void init_ij_led_pins(void) {
#if IJ_LED_IN_PIN >= 0
  pinMode(IJ_LED_IN_PIN, INPUT);
#endif
#if IJ_EXT_LED_OUT_PIN >= 0
  pinMode(IJ_EXT_LED_OUT_PIN, OUTPUT);
  digitalWrite(IJ_EXT_LED_OUT_PIN, LOW);
#endif
#if (IJ_LED_TYPE == IJ_LED_TYPE_GPIO_LOW || IJ_LED_TYPE == IJ_LED_TYPE_GPIO_HIGH) && IJ_LED_PIN >= 0
  pinMode(IJ_LED_PIN, OUTPUT);
#endif
  apply_ij_led_output(false);
}

static void poll_ij_led(void) {
#if IJ_LED_IN_PIN >= 0
  int cur = digitalRead(IJ_LED_IN_PIN) ? 1 : 0;
  if (cur != g_ij_led_state) {
    g_ij_led_state = cur;
    apply_ij_led_output(cur != 0);
    g_last_ui_key = "";
  }
#endif
}

static uint8_t g_stub_vram[32 * 24];
static uint8_t g_stub_font[256 * 8] = {0};
static uint8_t g_stub_pcg[32 * 8] = {0};

static int read_btn(void) {
#if defined(IJ_USE_M5_TOUCH_BTN)
  return M5.BtnA.isPressed() ? 1 : 0;
#else
  return (IJ_BTN_PIN >= 0 && digitalRead(IJ_BTN_PIN) == LOW) ? 1 : 0;
#endif
}

extern "C" {
  void ij_push_key(unsigned char ch) {
    if (ij_ps2_send_char((uint8_t)ch)) {
      return;
    }
    Serial1.write(ch);
    Serial.write(ch);
  }

  void ij_set_disp_rot(int rot) {
    g_disp_rot = rot & 3;
#if IJ_HAS_LCD
    M5.Display.setRotation(g_disp_rot);
    if (g_qr_mode == 0) g_last_ui_key = "";
    else g_qr_dirty = true;
#endif
  }

  int ij_get_disp_rot(void) { return g_disp_rot; }
  const uint8_t* ij_get_vram(void) { return g_stub_vram; }
  int ij_get_screen_w(void) { return 32; }
  int ij_get_screen_h(void) { return 24; }
  int ij_get_cursor_x(void) { return 0; }
  int ij_get_cursor_y(void) { return 0; }
  int ij_get_cursor_flg(void) { return 0; }
  int ij_get_screen_invert(void) { return 0; }
  const uint8_t* ij_get_font_rom(void) { return g_stub_font; }
  const uint8_t* ij_get_pcg_ram(void) { return g_stub_pcg; }
  int ij_get_pcg_start(void) { return 224; }
  void ij_sound_set_vol(int vol) { g_sound_vol = constrain(vol, 0, 100); }
  int ij_sound_get_vol(void) { return g_sound_vol; }
}

static void cardkb_init(void) {
  if (ij_ps2_get_mode() &&
      (IJ_KB_CLK == IJ_I2C_SDA || IJ_KB_CLK == IJ_I2C_SCL ||
       IJ_KB_DATA == IJ_I2C_SDA || IJ_KB_DATA == IJ_I2C_SCL)) {
    g_cardkb_present = false;
    return;
  }
  Wire.begin(IJ_I2C_SDA, IJ_I2C_SCL);
  Wire.beginTransmission(0x5F);
  if (Wire.endTransmission() == 0) {
    g_cardkb_present = true;
  } else {
    Wire.end();
    g_cardkb_present = false;
  }
}

static void cardkb_loop(void) {
  if (!g_cardkb_present) return;
  uint32_t now = millis();
  if (now - g_cardkb_last_ms < 25) return;
  g_cardkb_last_ms = now;
  if (Wire.requestFrom(0x5F, 1) == 1 && Wire.available()) {
    uint8_t c = (uint8_t)Wire.read();
    if (c == 0) return;
    switch (c) {
      case 0x0D: ij_push_key('\n'); break;
      case 0x08: ij_push_key(0x08); break;
      case 0x09: ij_push_key('\t'); break;
      case 0x1B: ij_push_key(27); break;
      case 0xB4: ij_push_key(28); break;
      case 0xB5: ij_push_key(30); break;
      case 0xB6: ij_push_key(31); break;
      case 0xB7: ij_push_key(29); break;
      default:
        if (c >= 0x20 && c <= 0x7E) ij_push_key(c);
        break;
    }
  }
}

#if IJ_HAS_LCD
static void draw_qr_screen(int mode) {
  bool is_ap = true;
  char ssid[48] = {0};
  char url[64] = {0};
  ij_micjack_get_qr_info(&is_ap, ssid, sizeof(ssid), url, sizeof(url));

  char qr_data[96] = {0};
  const char* title = "";
  const char* line1 = "";
  const char* line2 = "";
  if (mode == 1) {
    snprintf(qr_data, sizeof(qr_data), "WIFI:T:nopass;S:%s;;", ssid);
    title = "1/2 Wi-Fi AP";
    line1 = ssid;
    line2 = "BTN: Next URL";
  } else {
    snprintf(qr_data, sizeof(qr_data), "%s", url);
    title = is_ap ? "2/2 WebKbd" : "WebKbd URL";
    line1 = url;
    line2 = "micjack.local";
  }

  int w = M5.Display.width();
  int h = M5.Display.height();
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextDatum(top_center);
  M5.Display.setFont(&fonts::Font0);
  M5.Display.setTextSize((w >= 200 && h >= 200) ? 2 : 1);
  M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
  int header_h = (w >= 200 && h >= 200) ? 22 : 12;
  int footer_h = (w >= 200 && h >= 200) ? 38 : 22;
  M5.Display.drawString(title, w / 2, 2);

  int avail_w = w - 12;
  int avail_h = h - header_h - footer_h - 8;
  int qr_size = (avail_w < avail_h) ? avail_w : avail_h;
  if (qr_size < 58) qr_size = 58;
  int qx = (w - qr_size) / 2;
  int qy = header_h + (avail_h - qr_size) / 2;
  if (qy < header_h + 2) qy = header_h + 2;

  M5.Display.fillRect(qx - 4, qy - 4, qr_size + 8, qr_size + 8, TFT_WHITE);
  uint8_t ver = (strlen(qr_data) > 48) ? 4 : 3;
  M5.Display.qrcode(qr_data, qx, qy, qr_size, ver);

  M5.Display.setTextSize(1);
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  int fy = qy + qr_size + 6;
  if (fy + 8 <= h) M5.Display.drawString(line1, w / 2, fy);
  M5.Display.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (fy + 18 <= h) M5.Display.drawString(line2, w / 2, fy + 10);
  M5.Display.setTextDatum(top_left);
}

static void draw_status_screen(void) {
  bool is_ap = true;
  char ssid[48] = {0};
  char url[64] = {0};
  ij_micjack_get_qr_info(&is_ap, ssid, sizeof(ssid), url, sizeof(url));
  bool bt = ij_ble_kbd_is_connected();
  String key = String(is_ap ? "AP:" : "STA:") + ssid + "|" + url + "|" + (bt ? "1" : "0") + "|" + (g_cardkb_present ? "1" : "0") + "|" + (g_ij_led_state > 0 ? "1" : "0") + "|" + (ij_ps2_get_mode() ? "K" : "U");
  if (key == g_last_ui_key) return;
  g_last_ui_key = key;

  int w = M5.Display.width();
  int h = M5.Display.height();
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setFont(&fonts::Font0);
  M5.Display.setTextDatum(top_left);
  M5.Display.setTextSize((w >= 200) ? 2 : 1);
  M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
  M5.Display.drawString("MicJack 1.4", 4, 4);
#if IJ_LED_IN_PIN >= 0
  int r = (w >= 200) ? 6 : 4;
  int lx = w - r - 6;
  int ly = r + 5;
  if (g_ij_led_state > 0) M5.Display.fillCircle(lx, ly, r, TFT_RED);
  else M5.Display.drawCircle(lx, ly, r, TFT_DARKGREY);
#endif

  M5.Display.setTextSize(1);
  int y = (w >= 200) ? 26 : 16;
  int step = (h >= 160) ? 16 : 12;
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Display.drawString(IJ_BOARD_NAME, 4, y); y += step;
  M5.Display.setTextColor(is_ap ? TFT_YELLOW : TFT_GREEN, TFT_BLACK);
  M5.Display.drawString(is_ap ? (String("AP: ") + ssid) : (String("WiFi: ") + url), 4, y); y += step;
  M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  M5.Display.drawString("http://micjack.local/", 4, y); y += step;
  M5.Display.setTextColor(bt ? TFT_GREEN : TFT_DARKGREY, TFT_BLACK);
  M5.Display.drawString(bt ? "BLE KBD: CONNECTED" : "BLE KBD: OFF", 4, y); y += step;
  if (y + step <= h) {
    char buf[40];
    snprintf(buf, sizeof(buf), "UART TX:%d RX:%d", IJ_UART_TX, IJ_UART_RX);
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.drawString(buf, 4, y); y += step;
  }
  if (y + 10 <= h) {
    M5.Display.setTextColor(TFT_YELLOW, TFT_BLACK);
    M5.Display.drawString("Hold BTN: QR/WebKbd", 4, h - 12);
  }
}
#endif

void setup() {
  memset(g_stub_vram, ' ', sizeof(g_stub_vram));
#if IJ_IS_CARDPUTER
  auto cfg = M5.config();
#ifdef IJ_BOARD_CARDPUTER_ADV
  cfg.fallback_board = m5::board_t::board_M5CardputerADV;
#else
  cfg.fallback_board = m5::board_t::board_M5Cardputer;
#endif
  M5Cardputer.begin(cfg, true);
#elif IJ_HAS_LCD || defined(IJ_USE_M5_SPEAKER)
  auto cfg = M5.config();
#ifdef ARDUINO_m5stack_atoms3
  cfg.fallback_board = m5::board_t::board_M5AtomS3;
#endif
#if defined(IJ_BOARD_STICKC_PLUS2) || defined(ARDUINO_m5stack_stickc_plus2)
  cfg.fallback_board = m5::board_t::board_M5StickCPlus2;
#endif
#ifdef IJ_BOARD_STICK_S3
  cfg.fallback_board = m5::board_t::board_M5StickS3;
#endif
#if defined(IJ_BOARD_CORE2) || defined(ARDUINO_m5stack_core2)
  cfg.fallback_board = m5::board_t::board_M5StackCore2;
#endif
#if defined(IJ_BOARD_CORES3) || defined(ARDUINO_m5stack_cores3)
  cfg.fallback_board = m5::board_t::board_M5StackCoreS3;
#endif
#ifdef IJ_BOARD_ATOM_ECHO
  cfg.fallback_board = m5::board_t::board_M5AtomEcho;
#endif
  M5.begin(cfg);
#endif

#if IJ_HAS_LCD
  M5.Display.setRotation(g_disp_rot);
  M5.Display.setBrightness(200);
  M5.Display.fillScreen(TFT_BLACK);
#endif
  if (IJ_BTN_PIN >= 0) {
    pinMode(IJ_BTN_PIN, IJ_BTN_PULLUP ? INPUT_PULLUP : INPUT);
  }
  Serial.begin(115200);
  Serial1.begin(115200, SERIAL_8N1, IJ_UART_RX, IJ_UART_TX);
  delay(200);
  Serial.printf("\n[MicJack-M5 %s Boot] UART TX=%d RX=%d\r\n", IJ_BOARD_NAME, IJ_UART_TX, IJ_UART_RX);
  init_ij_led_pins();
  ij_micjack_init();
  cardkb_init();
#if IJ_HAS_LCD
  draw_status_screen();
#endif
}

void loop() {
  poll_ij_led();
  while (Serial1.available()) {
    ij_micjack_feed_byte((uint8_t)Serial1.read());
  }
  while (Serial.available()) {
    ij_micjack_feed_byte((uint8_t)Serial.read());
  }
  ij_micjack_loop();
  cardkb_loop();

#if IJ_IS_CARDPUTER
  M5Cardputer.update();
  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();
    for (auto c : status.word) {
      if (status.fn) {
        if (c == ';') { ij_push_key(30); continue; }
        if (c == '.') { ij_push_key(31); continue; }
        if (c == ',') { ij_push_key(28); continue; }
        if (c == '/') { ij_push_key(29); continue; }
        if (c == '`') { ij_push_key(27); continue; }
      }
      if (status.ctrl && (c == 'c' || c == 'C')) {
        ij_push_key(27);
        continue;
      }
      ij_push_key((unsigned char)c);
    }
    if (status.del) ij_push_key(0x08);
    if (status.enter) ij_push_key('\n');
    if (status.tab) ij_push_key('\t');
  }
#elif IJ_HAS_LCD || defined(IJ_USE_M5_SPEAKER)
  M5.update();
#endif

  {
    bool btn_now = (read_btn() != 0);
    uint32_t now_ms = millis();
    if (btn_now && !g_btn_prev) {
      g_btn_down_ms = now_ms;
      g_btn_long_handled = false;
    } else if (btn_now && !g_btn_long_handled && (now_ms - g_btn_down_ms >= 1500)) {
      g_btn_long_handled = true;
      ij_micjack_start_web_ap();
#if IJ_HAS_LCD
      bool is_ap = true;
      ij_micjack_get_qr_info(&is_ap, NULL, 0, NULL, 0);
      g_qr_mode = is_ap ? 1 : 2;
      g_qr_dirty = true;
#endif
    } else if (!btn_now && g_btn_prev) {
#if IJ_HAS_LCD
      if (!g_btn_long_handled && g_qr_mode > 0 && (now_ms - g_btn_down_ms >= 40)) {
        if (g_qr_mode == 1) {
          g_qr_mode = 2;
          g_qr_dirty = true;
        } else {
          g_qr_mode = 0;
          g_last_ui_key = "";
        }
      }
#endif
    }
    g_btn_prev = btn_now;
  }

#if IJ_HAS_LCD
  if (g_qr_mode > 0) {
    if (g_qr_dirty) {
      draw_qr_screen(g_qr_mode);
      g_qr_dirty = false;
    }
  } else {
    uint32_t now_ms = millis();
    if (now_ms - g_last_ui_ms >= 500) {
      g_last_ui_ms = now_ms;
      draw_status_screen();
    }
  }
#endif
  delay(10);
}
