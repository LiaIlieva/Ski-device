/* Host тестове на чистата логика: make test */
#include <stdio.h>
#include <string.h>
#include "app_config.h"
#include "haptics.h"
#include "protocol.h"
#include "rak_parse.h"
#include "safety.h"
#include "ubx.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static int feed(ubx_parser_t *p, const uint8_t *d, size_t n)
{
    int frames = 0;
    for (size_t i = 0; i < n; i++) frames += ubx_feed(p, d[i]);
    return frames;
}

static void test_ubx(void)
{
    uint8_t pl[92] = {0}, f[100];
    pl[20] = 3; pl[21] = 1; pl[23] = 11;
    int32_t lat = 418300000, speed = 15000;
    memcpy(pl + 28, &lat, 4); memcpy(pl + 60, &speed, 4);
    size_t n = ubx_frame(0x01, 0x07, pl, 92, f, sizeof f);
    CHECK(n == 100);
    ubx_parser_t p = {0}; gnss_pvt_t v;
    const uint8_t junk[] = {'$', 'G', 'N', 0xB5, 0x00, 0xB5};
    CHECK(feed(&p, junk, sizeof junk) == 0);
    CHECK(feed(&p, f, n) == 1);
    CHECK(ubx_decode_pvt(&p, &v));
    CHECK(v.fix_ok && v.num_sv == 11 && v.lat_e7 == lat && v.speed_mms == 15000);
    f[40] ^= 1;
    CHECK(feed(&p, f, n) == 0);
    f[40] ^= 1;
    CHECK(feed(&p, f, n) == 1);
    CHECK(ubx_frame(1, 7, pl, 92, f, 10) == 0);
    /* известна контролна сума: poll на MON-VER */
    CHECK(ubx_frame(0x0A, 0x04, pl, 0, f, sizeof f) == 8 && f[6] == 0x0E && f[7] == 0x34);
}

static void test_rak(void)
{
    rak_downlink_t d;
    CHECK(rak_parse_line("OK", &d) == RAK_LINE_OK);
    CHECK(rak_parse_line("AT_BUSY_ERROR", &d) == RAK_LINE_BUSY);
    CHECK(rak_parse_line("AT_NO_NETWORK_JOINED", &d) == RAK_LINE_NOT_JOINED);
    CHECK(rak_parse_line("AT_PARAM_ERROR", &d) == RAK_LINE_ERROR);
    CHECK(rak_parse_line("+EVT:JOINED", &d) == RAK_LINE_JOINED);
    CHECK(rak_parse_line("+EVT:JOIN FAILED", &d) == RAK_LINE_JOIN_FAILED);
    CHECK(rak_parse_line("+EVT:JOIN_FAILED_RX_TIMEOUT", &d) == RAK_LINE_JOIN_FAILED);
    CHECK(rak_parse_line("+EVT:TX_DONE", &d) == RAK_LINE_TX_DONE);
    CHECK(rak_parse_line("+EVT:RX_1:-70:8:UNICAST:10:0101050A3412", &d) == RAK_LINE_DOWNLINK);
    CHECK(d.port == 10 && d.len == 6 && d.data[1] == 1 && d.data[5] == 0x12);
    CHECK(rak_parse_line("+EVT:10:ab01", &d) == RAK_LINE_DOWNLINK && d.len == 2);
    CHECK(rak_parse_line("+EVT:RX_C:-70:8:UNICAST:10:ABC", &d) == RAK_LINE_OTHER);
    CHECK(rak_parse_line("+EVT:10:zz", &d) == RAK_LINE_OTHER);
    CHECK(rak_parse_line("+EVT:999:00", &d) == RAK_LINE_OTHER);
    CHECK(rak_parse_line("+EVT:10:000102030405060708090A0B0C0D0E0F10", &d) == RAK_LINE_OTHER);
    CHECK(rak_parse_line("+EVT:", &d) == RAK_LINE_OTHER);
    char h[5]; const uint8_t b[] = {0x0F, 0xA0};
    rak_hex_encode(b, 2, h);
    CHECK(strcmp(h, "0FA0") == 0);
}

static void test_protocol(void)
{
    telemetry_t t = { .flags = 7, .seq = 9, .num_sv = 12, .lat_e7 = 418300000, .lon_e7 = -234000000,
                      .speed_cms = 1800, .heading_deg = 271, .peak_mg = 4150 };
    uint8_t o[16];
    proto_encode_uplink(&t, o);
    printf("VECTOR ");
    for (int i = 0; i < 16; i++) printf("%02X", o[i]);
    printf("\n");
    CHECK(o[0] == 1 && o[12] == 0x08 && o[13] == 0x07 && o[14] == 135 && o[15] == 42);
    uint8_t d[6] = {1, CMD_COLLISION, 5, 8, 100, 0};
    downlink_cmd_t c;
    CHECK(proto_decode_downlink(d, 6, &c) && c.ttl_s == 8 && c.issued_tow16 == 100);
    CHECK(proto_is_fresh(&c, true, 105000));
    CHECK(!proto_is_fresh(&c, true, 109500));
    CHECK(!proto_is_fresh(&c, true, 90000));
    CHECK(proto_is_fresh(&c, false, 0));
    c.issued_tow16 = 65534;
    CHECK(proto_is_fresh(&c, true, 65538000));   /* превъртане на 16 бита */
    CHECK(!proto_decode_downlink(d, 5, &c));
    d[1] = 9;  CHECK(!proto_decode_downlink(d, 6, &c));
    d[0] = 2;  CHECK(!proto_decode_downlink(d, 6, &c));
}

static void test_overspeed(void)
{
    overspeed_t o;
    overspeed_init(&o, 1667);
    CHECK(!overspeed_update(&o, true, 1800, 0));
    CHECK(!overspeed_update(&o, true, 1800, 1999));
    CHECK(overspeed_update(&o, true, 1800, 2000));
    CHECK(overspeed_update(&o, true, 1600, 2100));    /* хистерезис */
    CHECK(!overspeed_update(&o, true, 1500, 2200));
    CHECK(!overspeed_update(&o, true, 1800, 3000));
    CHECK(!overspeed_update(&o, false, 1800, 6000));  /* лош GNSS нулира */
    CHECK(!overspeed_update(&o, true, 1800, 6001));
    CHECK(!overspeed_set_limit(&o, 0));
    CHECK(overspeed_set_limit(&o, 1000));
}

static void test_fall(void)
{
    const int16_t rest[3] = {0, 0, 2048}, hit[3] = {0, 0, 10240}, g0[3] = {0}, spin[3] = {3000, 0, 0};
    fall_t f = {0};
    CHECK(accel_magnitude_mg(rest) == 1000);
    const int16_t max[3] = {-32768, -32768, -32768};
    CHECK(accel_magnitude_mg(max) > 27000);
    CHECK(fall_update(&f, hit, g0, 100) == FALL_IMPACT);
    int confirmed = 0;
    for (uint32_t t = 110; t < 8000; t += 10) confirmed += fall_update(&f, rest, g0, t) == FALL_CONFIRMED;
    CHECK(confirmed == 1);
    memset(&f, 0, sizeof f);
    fall_update(&f, hit, g0, 100);
    confirmed = 0;
    for (uint32_t t = 110; t < 20000; t += 10) confirmed += fall_update(&f, rest, spin, t) == FALL_CONFIRMED;
    CHECK(confirmed == 0 && !f.armed);
}

static void test_haptics(void)
{
    haptics_t h = {0};
    CHECK(!haptics_update(&h, 0));
    CHECK(haptics_start(&h, HAPTIC_AVALANCHE, 5000, 1000));
    CHECK(haptics_update(&h, 1000));
    CHECK(!haptics_update(&h, 1850));
    CHECK(!haptics_start(&h, HAPTIC_OVERSPEED, 1000, 2000));
    CHECK(!haptics_update(&h, 6000));
    CHECK(haptics_start(&h, HAPTIC_OVERSPEED, 1000, 6001));
    CHECK(haptics_start(&h, HAPTIC_COLLISION, 1000, 6002));
    haptics_stop(&h);
    CHECK(!haptics_update(&h, 6003));
    CHECK(haptics_start(&h, HAPTIC_COLLISION, 1000, 0xFFFFFF00u)); /* превъртане на millis */
    CHECK(haptics_update(&h, 0xFFFFFF00u));
    CHECK(!haptics_update(&h, 0x00000400u));
}

int main(void)
{
    test_ubx(); test_rak(); test_protocol(); test_overspeed(); test_fall(); test_haptics();
    printf("%d проверки, %d грешки\n", checks, fails);
    return fails != 0;
}
