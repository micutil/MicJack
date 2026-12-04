#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include <Arduino.h>

// LED types:
// 0 = Virtual (shown on LCD status bar)
// 1 = WS2812/SK6812 RGB LED via RMT
// 2 = Simple GPIO LED (Active LOW)
// 3 = Simple GPIO LED (Active HIGH)
#define IJ_LED_TYPE_VIRTUAL   0
#define IJ_LED_TYPE_RGB       1
#define IJ_LED_TYPE_GPIO_LOW  2
#define IJ_LED_TYPE_GPIO_HIGH 3

#if defined(IJ_BOARD_GENERIC_ESP32)
  // Generic ESP32 (ESP-WROOM-32 / DevKitC, UART0, LED G2, Btn G0)
  #define IJ_BOARD_NAME      "Generic ESP32"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_GPIO_HIGH
  #define IJ_LED_PIN         2
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         0
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         21
  #define IJ_I2C_SCL         22
  #define IJ_UART_TX         17
  #define IJ_UART_RX         16
  #define IJ_KB_CLK          21
  #define IJ_KB_DATA         22
  #define IJ_LED_IN_PIN      15
  #define IJ_EXT_LED_OUT_PIN 2
  #define IJ_BUZZER_PIN      25
  static const uint8_t kOutPins[6] = {13, 14, 25, 26, 27, 33};
  static const uint8_t kInPins[4]  = {18, 19, 23, 32};
  static const uint8_t kAnaPins[6] = {34, 35, 36, 39, 32, 33};
  #define IJ_ILI_SCK  18
  #define IJ_ILI_MOSI 23
  #define IJ_ILI_DC   27
  #define IJ_ILI_CS   5
  #define IJ_ILI_RST  33

#elif defined(IJ_BOARD_GENERIC_ESP32C3)
  // Generic ESP32-C3 (DevKitM-1 / SuperMini / XIAO, USB-CDC, LED G8, Btn G9)
  #define IJ_BOARD_NAME      "Generic ESP32-C3"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_GPIO_LOW
  #define IJ_LED_PIN         8
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         9
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         4
  #define IJ_I2C_SCL         5
  #define IJ_UART_TX         21
  #define IJ_UART_RX         20
  #define IJ_KB_CLK          4
  #define IJ_KB_DATA         5
  #define IJ_LED_IN_PIN      6
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      2
  static const uint8_t kOutPins[6] = {0, 1, 2, 3, 6, 7};
  static const uint8_t kInPins[4]  = {4, 5, 10, 8};
  static const uint8_t kAnaPins[6] = {0, 1, 2, 3, 4, 5};
  #define IJ_ILI_SCK  4
  #define IJ_ILI_MOSI 6
  #define IJ_ILI_DC   5
  #define IJ_ILI_CS   7
  #define IJ_ILI_RST  3

#elif defined(IJ_BOARD_GENERIC_ESP32S3)
  // Generic ESP32-S3 (DevKitC-1, USB-CDC, RGB LED G48, Btn G0)
  #define IJ_BOARD_NAME      "Generic ESP32-S3"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_RGB
  #define IJ_LED_PIN         48
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         0
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         8
  #define IJ_I2C_SCL         9
  #define IJ_UART_TX         17
  #define IJ_UART_RX         18
  #define IJ_KB_CLK          8
  #define IJ_KB_DATA         9
  #define IJ_LED_IN_PIN      10
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      6
  static const uint8_t kOutPins[6] = {4, 5, 6, 7, 15, 16};
  static const uint8_t kInPins[4]  = {10, 11, 12, 13};
  static const uint8_t kAnaPins[6] = {1, 2, 3, 4, 5, 6};
  #define IJ_ILI_SCK  12
  #define IJ_ILI_MOSI 11
  #define IJ_ILI_DC   13
  #define IJ_ILI_CS   10
  #define IJ_ILI_RST  14

#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  // M5Stamp C3U Mate (ESP32-C3 RISC-V)
  #define IJ_BOARD_NAME      "M5Stamp C3U"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_RGB
  #define IJ_LED_PIN         2
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         9
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         8
  #define IJ_I2C_SCL         10
  #define IJ_UART_TX         21
  #define IJ_UART_RX         20
  #define IJ_KB_CLK          4
  #define IJ_KB_DATA         5
  #define IJ_LED_IN_PIN      6
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      3
  static const uint8_t kOutPins[6] = {0, 1, 3, 4, 5, 6};
  static const uint8_t kInPins[4]  = {7, 10, 4, 5};
  static const uint8_t kAnaPins[6] = {0, 1, 0, 3, 4, 5};
  #define IJ_ILI_SCK  4
  #define IJ_ILI_MOSI 6
  #define IJ_ILI_DC   5
  #define IJ_ILI_CS   7
  #define IJ_ILI_RST  3

#elif defined(IJ_BOARD_CARDPUTER_ADV)
  // M5Cardputer-Adv (Stamp-S3A, 240x135 LCD, I2C TCA8418 Keyboard, ES8311 Audio, 14P EXT)
  #define IJ_BOARD_NAME      "M5Cardputer-Adv"
  #define IJ_IS_CARDPUTER    1
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    0
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         0
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         2
  #define IJ_I2C_SCL         1
  #define IJ_UART_TX         43
  #define IJ_UART_RX         44
  #define IJ_KB_CLK          1
  #define IJ_KB_DATA         2
  #define IJ_LED_IN_PIN      13
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      -1
  #define IJ_USE_M5_SPEAKER  1
  static const uint8_t kOutPins[6] = {1, 2, 3, 4, 5, 6};
  static const uint8_t kInPins[4]  = {13, 15, 1, 2};
  static const uint8_t kAnaPins[6] = {1, 2, 3, 4, 5, 6};
  #define IJ_ILI_SCK  4
  #define IJ_ILI_MOSI 6
  #define IJ_ILI_DC   5
  #define IJ_ILI_CS   13
  #define IJ_ILI_RST  15
  #define IJ_SD_CS_PIN       12
  #define IJ_SD_SCK_PIN      40
  #define IJ_SD_MISO_PIN     39
  #define IJ_SD_MOSI_PIN     14
  #define IJ_SD_DEDICATED_SPI 1

#elif defined(IJ_BOARD_CARDPUTER) || defined(ARDUINO_m5stack_cardputer)
  // M5Cardputer (Stamp-S3, 240x135 LCD, GPIO Matrix Keyboard, I2S Speaker, Grove Port.A)
  #define IJ_BOARD_NAME      "M5Cardputer"
  #define IJ_IS_CARDPUTER    1
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    0
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         0
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         2
  #define IJ_I2C_SCL         1
  #define IJ_UART_TX         43
  #define IJ_UART_RX         44
  #define IJ_KB_CLK          2
  #define IJ_KB_DATA         1
  #define IJ_LED_IN_PIN      -1
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      -1
  #define IJ_USE_M5_SPEAKER  1
  static const uint8_t kOutPins[6] = {1, 2, 1, 2, 1, 2}; // Avoid keyboard matrix pins
  static const uint8_t kInPins[4]  = {1, 2, 0, 0};
  static const uint8_t kAnaPins[6] = {1, 2, 1, 2, 1, 2};
  #define IJ_SD_CS_PIN       12
  #define IJ_SD_SCK_PIN      40
  #define IJ_SD_MISO_PIN     39
  #define IJ_SD_MOSI_PIN     14
  #define IJ_SD_DEDICATED_SPI 1

#elif defined(IJ_BOARD_STICK_S3)
  // M5StickS3 (ESP32-S3-PICO-1-N8R8, 1.14" 135x240 IPS LCD, ES8311 Audio, M5PM1)
  #define IJ_BOARD_NAME      "M5StickS3"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    1
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         11
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         9
  #define IJ_I2C_SCL         10
  #define IJ_UART_TX         43
  #define IJ_UART_RX         44
  #define IJ_KB_CLK          9
  #define IJ_KB_DATA         10
  #define IJ_LED_IN_PIN      7
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      -1
  #define IJ_USE_M5_SPEAKER  1
  static const uint8_t kOutPins[6] = {1, 2, 3, 4, 5, 6};
  static const uint8_t kInPins[4]  = {7, 8, 9, 10};
  static const uint8_t kAnaPins[6] = {1, 2, 3, 4, 5, 6};
  #define IJ_ILI_SCK  4
  #define IJ_ILI_MOSI 6
  #define IJ_ILI_DC   5
  #define IJ_ILI_CS   7
  #define IJ_ILI_RST  3

#elif defined(ARDUINO_m5stack_stamp_s3)
  // M5Stamp S3 (ESP32-S3FN8, USB-CDC, RGB LED G21, Btn G0)
  #define IJ_BOARD_NAME      "M5Stamp S3"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_RGB
  #define IJ_LED_PIN         21
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         0
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         13
  #define IJ_I2C_SCL         15
  #define IJ_UART_TX         43
  #define IJ_UART_RX         44
  #define IJ_KB_CLK          7
  #define IJ_KB_DATA         9
  #define IJ_LED_IN_PIN      5
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      5
  static const uint8_t kOutPins[6] = {1, 3, 5, 7, 9, 11};
  static const uint8_t kInPins[4]  = {13, 15, 7, 9};
  static const uint8_t kAnaPins[6] = {1, 3, 1, 5, 7, 9};
  #define IJ_ILI_SCK  7
  #define IJ_ILI_MOSI 9
  #define IJ_ILI_DC   5
  #define IJ_ILI_CS   11
  #define IJ_ILI_RST  3

#elif defined(ARDUINO_m5stack_stamp_pico)
  // M5Stamp Pico (ESP32-PICO-D4, RGB LED G27, Btn G39)
  #define IJ_BOARD_NAME      "M5Stamp Pico"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_RGB
  #define IJ_LED_PIN         27
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         39
  #define IJ_BTN_PULLUP      0
  #define IJ_I2C_SDA         32
  #define IJ_I2C_SCL         33
  #define IJ_UART_TX         22
  #define IJ_UART_RX         21
  #define IJ_KB_CLK          18
  #define IJ_KB_DATA         19
  #define IJ_LED_IN_PIN      25
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      25
  static const uint8_t kOutPins[6] = {18, 19, 25, 26, 21, 22};
  static const uint8_t kInPins[4]  = {32, 33, 26, 36};
  static const uint8_t kAnaPins[6] = {32, 33, 32, 36, 25, 26};
  #define IJ_ILI_SCK  18
  #define IJ_ILI_MOSI 26
  #define IJ_ILI_DC   21
  #define IJ_ILI_CS   22
  #define IJ_ILI_RST  25

#elif defined(ARDUINO_m5stack_atoms3)
  // M5AtomS3 (ESP32-S3, 0.85" 128x128 LCD)
  #define IJ_BOARD_NAME      "M5AtomS3"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    0
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         41
  #define IJ_BTN_PULLUP      1
  #define IJ_I2C_SDA         2
  #define IJ_I2C_SCL         1
  #define IJ_UART_TX         6
  #define IJ_UART_RX         5
  #define IJ_KB_CLK          7
  #define IJ_KB_DATA         8
  #define IJ_LED_IN_PIN      38
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      7
  static const uint8_t kOutPins[6] = {5, 6, 7, 8, 38, 39};
  static const uint8_t kInPins[4]  = {1, 2, 8, 38};
  static const uint8_t kAnaPins[6] = {5, 6, 5, 7, 8, 1};
  #define IJ_ILI_SCK  5
  #define IJ_ILI_MOSI 6
  #define IJ_ILI_DC   7
  #define IJ_ILI_CS   8
  #define IJ_ILI_RST  38

#elif defined(IJ_BOARD_STICKC_PLUS2) || defined(ARDUINO_m5stack_stickc_plus2)
  // M5StickC Plus2 (ESP32-PICO-V3-02, 1.14" 135x240 LCD, Buzzer G2, Hold G4)
  #define IJ_BOARD_NAME      "M5StickC Plus2"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    1
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL // Avoid G19 backlight conflict
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         37
  #define IJ_BTN_PULLUP      0
  #define IJ_I2C_SDA         32
  #define IJ_I2C_SCL         33
  #define IJ_UART_TX         0
  #define IJ_UART_RX         26
  #define IJ_KB_CLK          33
  #define IJ_KB_DATA         32
  #define IJ_LED_IN_PIN      36
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      2
  static const uint8_t kOutPins[6] = {0, 26, 25, 32, 33, 36}; // Avoid G4 HOLD and G2 buzzer
  static const uint8_t kInPins[4]  = {39, 36, 32, 33};
  static const uint8_t kAnaPins[6] = {36, 32, 36, 33, 25, 26};
  #define IJ_ILI_SCK  26
  #define IJ_ILI_MOSI 25
  #define IJ_ILI_DC   32
  #define IJ_ILI_CS   33
  #define IJ_ILI_RST  -1

#elif defined(ARDUINO_m5stack_stickc_plus)
  // M5StickC Plus (ESP32-PICO-D4, 1.14" 135x240 LCD, Buzzer, Red LED)
  #define IJ_BOARD_NAME      "M5StickC Plus"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    1
  #define IJ_LED_TYPE        IJ_LED_TYPE_GPIO_LOW
  #define IJ_LED_PIN         10
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         37
  #define IJ_BTN_PULLUP      0
  #define IJ_I2C_SDA         32
  #define IJ_I2C_SCL         33
  #define IJ_UART_TX         0
  #define IJ_UART_RX         26
  #define IJ_KB_CLK          33
  #define IJ_KB_DATA         32
  #define IJ_LED_IN_PIN      36
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      2
  static const uint8_t kOutPins[6] = {0, 26, 25, 32, 33, 36}; // Avoid floating G2 buzzer pin
  static const uint8_t kInPins[4]  = {39, 36, 32, 33};
  static const uint8_t kAnaPins[6] = {36, 32, 36, 33, 25, 26};
  #define IJ_ILI_SCK  26
  #define IJ_ILI_MOSI 25
  #define IJ_ILI_DC   32
  #define IJ_ILI_CS   33
  #define IJ_ILI_RST  -1

#elif defined(IJ_BOARD_CORES3) || defined(ARDUINO_m5stack_cores3)
  // M5Stack CoreS3 (ESP32-S3, 2.0" 320x240 LCD, Touch BtnA/B/C, AW88298 Speaker)
  #define IJ_BOARD_NAME      "M5Stack CoreS3"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    0
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         -1
  #define IJ_BTN_PULLUP      0
  #define IJ_USE_M5_TOUCH_BTN 1
  #define IJ_I2C_SDA         2
  #define IJ_I2C_SCL         1
  #define IJ_UART_TX         17
  #define IJ_UART_RX         18
  #define IJ_KB_CLK          2
  #define IJ_KB_DATA         1
  #define IJ_LED_IN_PIN      8
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      -1
  #define IJ_USE_M5_SPEAKER  1
  static const uint8_t kOutPins[6] = {2, 1, 8, 9, 17, 18}; // Port A/B/C
  static const uint8_t kInPins[4]  = {8, 9, 8, 9};         // IN1/2=Touch BtnB/C, IN3/4=Port B
  static const uint8_t kAnaPins[6] = {1, 2, 8, 9, 5, 6};
  #define IJ_ILI_SCK  5
  #define IJ_ILI_MOSI 6
  #define IJ_ILI_DC   7
  #define IJ_ILI_CS   8
  #define IJ_ILI_RST  9
  #define IJ_SD_CS_PIN       4
  #define IJ_SD_SCK_PIN      36
  #define IJ_SD_MISO_PIN     35
  #define IJ_SD_MOSI_PIN     37

#elif defined(IJ_BOARD_CORE2) || defined(ARDUINO_m5stack_core2)
  // M5Stack Core2 (ESP32, 2.0" 320x240 LCD, Touch BtnA/B/C, NS4168 I2S Speaker)
  #define IJ_BOARD_NAME      "M5Stack Core2"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    0
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         -1
  #define IJ_BTN_PULLUP      0
  #define IJ_USE_M5_TOUCH_BTN 1
  #define IJ_I2C_SDA         32
  #define IJ_I2C_SCL         33
  #define IJ_UART_TX         14
  #define IJ_UART_RX         13
  #define IJ_KB_CLK          32
  #define IJ_KB_DATA         33
  #define IJ_LED_IN_PIN      35
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      -1
  #define IJ_USE_M5_SPEAKER  1
  static const uint8_t kOutPins[6] = {26, 25, 27, 32, 13, 14}; // Avoid I2S(0,2,12), SD/LCD(4,5,18,19,23,38)
  static const uint8_t kInPins[4]  = {35, 36, 35, 36};         // IN1/2=Touch BtnB/C, IN3/4=G35/G36
  static const uint8_t kAnaPins[6] = {35, 36, 35, 36, 26, 25};
  #define IJ_ILI_SCK  33
  #define IJ_ILI_MOSI 27
  #define IJ_ILI_DC   25
  #define IJ_ILI_CS   26
  #define IJ_ILI_RST  13
  #define IJ_SD_CS_PIN       4

#elif defined(ARDUINO_m5stack_core)
  // M5Stack Core / Basic (ESP32, 2.0" 320x240 LCD, Speaker)
  #define IJ_BOARD_NAME      "M5Stack Core"
  #define IJ_HAS_LCD         1
  #define IJ_LCD_ROTATION    0
  #define IJ_LED_TYPE        IJ_LED_TYPE_VIRTUAL
  #define IJ_LED_PIN         -1
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  48
  #define IJ_BTN_PIN         39
  #define IJ_BTN_PULLUP      0
  #define IJ_I2C_SDA         21
  #define IJ_I2C_SCL         22
  #define IJ_UART_TX         17
  #define IJ_UART_RX         16
  #define IJ_KB_CLK          21
  #define IJ_KB_DATA         22
  #define IJ_LED_IN_PIN      35
  #define IJ_EXT_LED_OUT_PIN 2
  #define IJ_BUZZER_PIN      25
  static const uint8_t kOutPins[6] = {2, 5, 13, 26, 16, 17}; // Avoid floating G25 speaker pin
  static const uint8_t kInPins[4]  = {38, 37, 35, 36};
  static const uint8_t kAnaPins[6] = {35, 36, 35, 36, 26, 2};
  #define IJ_ILI_SCK  18
  #define IJ_ILI_MOSI 23
  #define IJ_ILI_DC   26
  #define IJ_ILI_CS   5
  #define IJ_ILI_RST  13
  #define IJ_SD_CS_PIN       4

#elif defined(IJ_BOARD_ATOM_ECHO)
  // M5Atom Echo (ESP32-PICO-D4, Built-in I2S Speaker G19/G22/G33, RGB LED G27, Btn G39)
  #define IJ_BOARD_NAME      "M5Atom Echo"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_RGB
  #define IJ_LED_PIN         27
  #define IJ_LED_COUNT       1
  #define IJ_LED_BRIGHTNESS  32
  #define IJ_BTN_PIN         39
  #define IJ_BTN_PULLUP      0
  #define IJ_I2C_SDA         26
  #define IJ_I2C_SCL         32
  #define IJ_UART_TX         21
  #define IJ_UART_RX         25
  #define IJ_KB_CLK          26
  #define IJ_KB_DATA         32
  #define IJ_LED_IN_PIN      -1
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      -1
  #define IJ_USE_M5_SPEAKER  1
  static const uint8_t kOutPins[6] = {26, 32, 21, 25, 21, 25}; // Protect I2S speaker G19/G22/G33
  static const uint8_t kInPins[4]  = {26, 32, 21, 25};
  static const uint8_t kAnaPins[6] = {32, 32, 26, 25, 26, 32};
  #define IJ_ILI_SCK  26
  #define IJ_ILI_MOSI 32
  #define IJ_ILI_DC   21
  #define IJ_ILI_CS   25
  #define IJ_ILI_RST  -1

#else
  // M5Atom Lite / M5Atom Matrix (ESP32-PICO-D4)
  #define IJ_BOARD_NAME      "M5Atom Lite/Matrix"
  #define IJ_HAS_LCD         0
  #define IJ_LED_TYPE        IJ_LED_TYPE_RGB
  #define IJ_LED_PIN         27
  #define IJ_LED_COUNT       25   // Works for both Atom Lite (1 LED) and Atom Matrix (5x5=25 LEDs)
  #define IJ_LED_BRIGHTNESS  24
  #define IJ_BTN_PIN         39
  #define IJ_BTN_PULLUP      0
  #define IJ_I2C_SDA         26
  #define IJ_I2C_SCL         32
  #define IJ_UART_TX         22
  #define IJ_UART_RX         19
  #define IJ_KB_CLK          21
  #define IJ_KB_DATA         25
  #define IJ_LED_IN_PIN      33
  #define IJ_EXT_LED_OUT_PIN -1
  #define IJ_BUZZER_PIN      23
  static const uint8_t kOutPins[6] = {22, 19, 23, 33, 21, 25};
  static const uint8_t kInPins[4]  = {26, 32, 33, 25};
  static const uint8_t kAnaPins[6] = {33, 32, 33, 33, 32, 25};
  #define IJ_ILI_SCK  22
  #define IJ_ILI_MOSI 19
  #define IJ_ILI_DC   23
  #define IJ_ILI_CS   33
  #define IJ_ILI_RST  21
#endif

#ifndef IJ_EXT_ILI9341
#define IJ_EXT_ILI9341 0
#endif

#define IJ_USE_DISPLAY (IJ_HAS_LCD || IJ_EXT_ILI9341)

#endif
