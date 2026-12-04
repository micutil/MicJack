#ifndef __IJ_PS2_KBD_H__
#define __IJ_PS2_KBD_H__

#include <Arduino.h>

void ij_ps2_init(int clk_pin, int data_pin);
void ij_ps2_set_mode(bool enabled);
bool ij_ps2_get_mode(void);
bool ij_ps2_is_active(void);
void ij_ps2_reset_active(void);
void ij_ps2_poll(void);
bool ij_ps2_send_char(uint8_t ch);

#endif
