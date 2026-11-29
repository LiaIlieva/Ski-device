#include "protocol.h"

static void put32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i));
}

void proto_encode_uplink(const telemetry_t *t, uint8_t out[PROTO_UPLINK_LEN])
{
    uint32_t peak = (t->peak_mg + 50u) / 100u;
    out[0] = PROTO_VERSION;
    out[1] = t->flags;
    out[2] = t->seq;
    out[3] = t->num_sv;
    put32(&out[4], (uint32_t)t->lat_e7);
    put32(&out[8], (uint32_t)t->lon_e7);
    out[12] = (uint8_t)t->speed_cms;
    out[13] = (uint8_t)(t->speed_cms >> 8);
    out[14] = (uint8_t)((t->heading_deg % 360u) / 2u);
    out[15] = (uint8_t)(peak > 255u ? 255u : peak);
}

bool proto_decode_downlink(const uint8_t *d, size_t len, downlink_cmd_t *o)
{
    if (len != 6u || d[0] != PROTO_VERSION) return false;
    if (d[1] > CMD_SLOW_DOWN && d[1] != CMD_SET_LIMIT) return false;
    o->cmd = (command_t)d[1];
    o->alert_id = d[2];
    o->ttl_s = d[3];
    o->issued_tow16 = (uint16_t)(d[4] | ((uint16_t)d[5] << 8));
    o->limit_cms = (uint16_t)(d[2] | ((uint16_t)d[3] << 8));
    return true;
}

bool proto_is_fresh(const downlink_cmd_t *c, bool have_time, uint32_t itow_ms)
{
    if (!have_time) return true;
    uint16_t now16 = (uint16_t)(itow_ms / 1000u);
    int16_t age = (int16_t)(uint16_t)(now16 - c->issued_tow16);
    return age >= -5 && age <= (int16_t)c->ttl_s; /* -5 s толеранс на часовника */
}
