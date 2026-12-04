#ifndef __IJ_MICJACK_H__
#define __IJ_MICJACK_H__

#include <stdint.h>
#include <stdbool.h>

void ij_micjack_init(void);
void ij_micjack_loop(void);
void ij_micjack_feed_byte(uint8_t b);
void ij_micjack_start_web_ap(void);
void ij_micjack_get_qr_info(bool* is_ap, char* ap_ssid, int ssid_len, char* url, int url_len);

#endif
