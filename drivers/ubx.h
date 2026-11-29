/* Чист (без хардуер) UBX парсер и builder -> тества се на компютър. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UBX_MAX_PAYLOAD 92u

typedef struct {
    uint8_t  state, cls, id, ck_a, ck_b, rx_a;
    uint16_t len, pos;
    uint8_t  payload[UBX_MAX_PAYLOAD];
} ubx_parser_t;

typedef struct {
    uint32_t itow_ms;
    int32_t  lat_e7, lon_e7, alt_msl_mm, heading_e5;
    uint32_t h_acc_mm, speed_mms, s_acc_mms;
    uint8_t  fix_type, num_sv;
    bool     fix_ok;
} gnss_pvt_t;

/* true, когато е получена цяла рамка с вярна контролна сума. */
bool ubx_feed(ubx_parser_t *p, uint8_t byte);
bool ubx_decode_pvt(const ubx_parser_t *p, gnss_pvt_t *out);
/* Връща дължината на рамката или 0, ако буферът е малък. */
size_t ubx_frame(uint8_t cls, uint8_t id, const uint8_t *payload, uint16_t len,
                 uint8_t *out, size_t cap);
