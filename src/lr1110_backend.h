#pragma once
#include "sx1262.h"
// Same status and configuration contract, independent implementation.
void lr1110_set_config(const SX1262Config &config);
int lr1110_init();
int lr1110_sleep();
int lr1110_send_start(const uint8_t *buf, size_t length);
int lr1110_send_poll();
int lr1110_start_receive();
int lr1110_poll_irq(uint16_t *irq);
int lr1110_read_received(uint8_t *buf, size_t cap, size_t *out_len, int8_t *out_rssi);
