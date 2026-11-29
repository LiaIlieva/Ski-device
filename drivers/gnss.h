#pragma once
#include "ubx.h"

void gnss_init(uint32_t now);
/* Обработва UART; връща true при ново NAV-PVT измерване. */
bool gnss_poll(uint32_t now);
const gnss_pvt_t *gnss_last(void);
bool gnss_alive(uint32_t now);                 /* пристигат пресни съобщения */
bool gnss_position_valid(uint32_t now);
bool gnss_speed_valid(uint32_t now);
