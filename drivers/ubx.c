// MCU: u blox
#include "ubx.h"

enum { S_SYNC1, S_SYNC2, S_CLASS, S_ID, S_LEN1, S_LEN2, S_DATA, S_CKA, S_CKB };

static void ck(ubx_parser_t *p, uint8_t b)
{
    p->ck_a = (uint8_t)(p->ck_a + b);
    p->ck_b = (uint8_t)(p->ck_b + p->ck_a);
}

bool ubx_feed(ubx_parser_t *p, uint8_t b)
{
    switch (p->state) {
    case S_SYNC1: if (b == 0xB5u) p->state = S_SYNC2; break;
    case S_SYNC2:
        p->state = (b == 0x62u) ? S_CLASS : (b == 0xB5u) ? S_SYNC2 : S_SYNC1;
        p->ck_a = p->ck_b = 0;
        break;
    case S_CLASS: p->cls = b; ck(p, b); p->state = S_ID; break;
    case S_ID:    p->id = b;  ck(p, b); p->state = S_LEN1; break;
    case S_LEN1:  p->len = b; ck(p, b); p->state = S_LEN2; break;
    case S_LEN2:
        p->len = (uint16_t)(p->len | ((uint16_t)b << 8)); ck(p, b); p->pos = 0;
        /* Не чакаме прекалено дълги (вероятно повредени) рамки. */
        p->state = (p->len > UBX_MAX_PAYLOAD) ? S_SYNC1 : (p->len ? S_DATA : S_CKA);
        break;
    case S_DATA:
        p->payload[p->pos++] = b; ck(p, b);
        if (p->pos >= p->len) p->state = S_CKA;
        break;
    case S_CKA: p->rx_a = b; p->state = S_CKB; break;
    case S_CKB:
        p->state = S_SYNC1;
        return p->rx_a == p->ck_a && b == p->ck_b;
    default: p->state = S_SYNC1; break;
    }
    return false;
}

static uint32_t le32(const uint8_t *d)
{
    return (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
}

bool ubx_decode_pvt(const ubx_parser_t *p, gnss_pvt_t *o)
{
    if (p->cls != 0x01u || p->id != 0x07u || p->len != 92u) return false;
    const uint8_t *d = p->payload;
    int32_t speed = (int32_t)le32(d + 60);
    o->itow_ms    = le32(d + 0);
    o->fix_type   = d[20];
    o->fix_ok     = (d[21] & 0x01u) != 0u && (d[20] == 3u || d[20] == 4u);
    o->num_sv     = d[23];
    o->lon_e7     = (int32_t)le32(d + 24);
    o->lat_e7     = (int32_t)le32(d + 28);
    o->alt_msl_mm = (int32_t)le32(d + 36);
    o->h_acc_mm   = le32(d + 40);
    o->speed_mms  = speed < 0 ? 0u : (uint32_t)speed;
    o->heading_e5 = (int32_t)le32(d + 64);
    o->s_acc_mms  = le32(d + 68);
    return true;
}

size_t ubx_frame(uint8_t cls, uint8_t id, const uint8_t *payload, uint16_t len,
                 uint8_t *out, size_t cap)
{
    size_t total = (size_t)len + 8u;
    if (cap < total) return 0;
    out[0] = 0xB5u; out[1] = 0x62u; out[2] = cls; out[3] = id;
    out[4] = (uint8_t)len; out[5] = (uint8_t)(len >> 8);
    for (uint16_t i = 0; i < len; i++) out[6 + i] = payload[i];
    uint8_t a = 0, b = 0;
    for (size_t i = 2; i < total - 2u; i++) { a = (uint8_t)(a + out[i]); b = (uint8_t)(b + a); }
    out[total - 2u] = a; out[total - 1u] = b;
    return total;
}
