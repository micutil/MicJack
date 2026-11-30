#ifndef __MJBOARD_H__
#define __MJBOARD_H__

#include <Arduino.h>

// Auto-detect board from Arduino FQBN defines unless explicitly overridden
#if !defined(ARDUINO_ESP8266_MODULE) && !defined(ARDUINO_ESP32_MODULE) && \
    !defined(ARDUINO_M5Stack_ESP32) && !defined(ARDUINO_M5StickC_ESP32) && \
    !defined(ARDUINO_M5StickC_PLUS_ESP32) && !defined(ARDUINO_M5Atom_ESP32)
  #if defined(ESP8266)
    #define ARDUINO_ESP8266_MODULE
  #elif defined(ARDUINO_m5stack_core) || defined(ARDUINO_M5Stack_Core_ESP32)
    #define ARDUINO_M5Stack_ESP32
  #elif defined(ARDUINO_m5stack_stickc_plus) || defined(ARDUINO_M5Stick_C_Plus)
    #define ARDUINO_M5StickC_PLUS_ESP32
  #elif defined(ARDUINO_m5stack_stickc) || defined(ARDUINO_M5Stick_C)
    #define ARDUINO_M5StickC_ESP32
  #elif defined(ARDUINO_m5stack_atom) || defined(ARDUINO_M5Stack_ATOM)
    #define ARDUINO_M5Atom_ESP32
  #elif defined(ARDUINO_ARCH_ESP32)
    #define ARDUINO_ESP32_MODULE
  #else
    #define ARDUINO_M5Stack_ESP32
  #endif
#endif

#ifdef ARDUINO_ESP8266_MODULE
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
#else
  #include <WiFi.h>
  #include <WebServer.h>
#endif

#if defined(ARDUINO_M5Stack_ESP32)
  #define DWidth 320
  #define DHeight 240
#elif defined(ARDUINO_M5StickC_ESP32)
  #define DWidth 160
  #define DHeight 80
#elif defined(ARDUINO_M5StickC_PLUS_ESP32)
  #define DWidth 240
  #define DHeight 135
#endif

#endif //__MJBOARD_H__
