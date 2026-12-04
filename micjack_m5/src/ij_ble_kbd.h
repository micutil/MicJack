#ifndef __IJ_BLE_KBD_H__
#define __IJ_BLE_KBD_H__

#include <Arduino.h>

void ij_ble_kbd_init(void);
void ij_ble_kbd_loop(void);
void ij_ble_kbd_handle_cmd(const String& subcmd);
bool ij_ble_kbd_is_connected(void);

#endif
