/* Неблокираща машина на състоянията за RAK3172 през AT команди. */
#pragma once
#include "rak_parse.h"

void rak_init(uint32_t now);
void rak_poll(uint32_t now);
bool rak_is_joined(void);
bool rak_can_send(uint32_t now);   /* joined, свободен и спазен минимален интервал */
bool rak_send(uint8_t port, const uint8_t *data, size_t len, uint32_t now); /* len <= 32 */
bool rak_take_downlink(rak_downlink_t *out);
