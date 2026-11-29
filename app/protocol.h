/* Двоичен протокол устройство <-> сървър. Всички числа са little-endian.
 *
 * Uplink (FPort 2, 16 B):
 *  0 версия=1 | 1 флагове | 2 seq | 3 удовлетворени сателити
 *  4..7 lat*1e7 | 8..11 lon*1e7 | 12..13 скорост cm/s
 *  14 курс (стъпка 2°) | 15 пиково ускорение (стъпка 0.1 g)
 *
 * Downlink (FPort 10, 6 B):
 *  0 версия=1 | 1 команда | 2 alert_id | 3 TTL (s)
 *  4..5 време на издаване: (GPS time-of-week в секунди) & 0xFFFF
 *  За CMD_SET_LIMIT: 2..3 = лимит в cm/s, 4..5 = 0 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PROTO_VERSION     1u
#define PROTO_UPLINK_LEN 16u

#define FLAG_POS_VALID    0x01u
#define FLAG_SPEED_VALID  0x02u
#define FLAG_OVERSPEED    0x04u
#define FLAG_IMPACT       0x08u
#define FLAG_FALL         0x10u
#define FLAG_IMU_FAULT    0x20u
#define FLAG_GNSS_FAULT   0x40u

typedef enum {
    CMD_CANCEL = 0, CMD_COLLISION = 1, CMD_AVALANCHE = 2,
    CMD_WEATHER = 3, CMD_SLOW_DOWN = 4, CMD_SET_LIMIT = 16
} command_t;

typedef struct {
    uint8_t  flags, seq, num_sv;
    int32_t  lat_e7, lon_e7;
    uint16_t speed_cms;
    uint16_t heading_deg;
    uint16_t peak_mg;
} telemetry_t;

typedef struct {
    command_t cmd;
    uint8_t   alert_id, ttl_s;
    uint16_t  issued_tow16, limit_cms;
} downlink_cmd_t;

void proto_encode_uplink(const telemetry_t *t, uint8_t out[PROTO_UPLINK_LEN]);
bool proto_decode_downlink(const uint8_t *d, size_t len, downlink_cmd_t *out);
/* have_time=false -> не можем да проверим възрастта и приемаме съобщението. */
bool proto_is_fresh(const downlink_cmd_t *c, bool have_time, uint32_t itow_ms);
