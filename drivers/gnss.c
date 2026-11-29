// gnss: u-block
#include "gnss.h"
#include "app_config.h"
#include "board.h"

static ubx_parser_t s_parser;
static gnss_pvt_t   s_pvt;
static uint32_t     s_last_rx, s_last_cfg;
static bool         s_have;

#define K32(v) (uint8_t)(v), (uint8_t)((v) >> 8), (uint8_t)((v) >> 16), (uint8_t)((v) >> 24)
#define V16(v) (uint8_t)(v), (uint8_t)((v) >> 8)

static void send_valset(const uint8_t *payload, uint16_t len)
{
    uint8_t frame[64];
    size_t n = ubx_frame(0x06u, 0x8Au, payload, len, frame, sizeof frame);
    if (n) (void)uart_write(UART_GNSS, frame, n);
}

/* Настройва само RAM слоя, затова е безопасно да се повтаря. */
static void configure(void)
{
    static const uint8_t baud[] = {
        0x00, 0x01, 0x00, 0x00,
        K32(0x40520001u), K32((uint32_t)CFG_GNSS_BAUD),      /* UART1 baud */
    };
    static const uint8_t setup[] = {
        0x00, 0x01, 0x00, 0x00,
        K32(0x10740001u), 1,                                 /* UBX out  */
        K32(0x10740002u), 0,                                 /* NMEA out */
        K32(0x30210001u), V16(CFG_GNSS_PERIOD_MS),           /* rate     */
        K32(0x20110021u), 0,                                 /* dynModel: portable */
        K32(0x20910007u), 1,                                 /* NAV-PVT  */
    };
    /* Модулът стартира на 9600; ако вече е на новата скорост, това се игнорира. */
    uart_init(UART_GNSS, 9600u);
    send_valset(baud, sizeof baud);
    delay_ms(100);
    uart_init(UART_GNSS, CFG_GNSS_BAUD);
    send_valset(setup, sizeof setup);
}

void gnss_init(uint32_t now)
{
    delay_ms(500); /* време за boot на модула */
    configure();
    s_last_cfg = now;
}

bool gnss_poll(uint32_t now)
{
    bool fresh = false;
    uint8_t b;
    for (int i = 0; i < 256 && uart_read(UART_GNSS, &b); i++) {
        if (ubx_feed(&s_parser, b) && ubx_decode_pvt(&s_parser, &s_pvt)) {
            s_last_rx = now;
            s_have = fresh = true;
        }
    }
    /* Самовъзстановяване: няма PVT -> настрой отново. */
    if (!gnss_alive(now) && now - s_last_cfg >= CFG_GNSS_RECONFIG_MS) {
        s_last_cfg = now;
        configure();
    }
    return fresh;
}

const gnss_pvt_t *gnss_last(void) { return &s_pvt; }

bool gnss_alive(uint32_t now) { return s_have && now - s_last_rx <= CFG_GNSS_STALE_MS; }

bool gnss_position_valid(uint32_t now)
{
    return gnss_alive(now) && s_pvt.fix_ok && s_pvt.num_sv >= CFG_GNSS_MIN_SV
        && s_pvt.h_acc_mm <= CFG_GNSS_MAX_HACC_MM;
}

bool gnss_speed_valid(uint32_t now)
{
    return gnss_position_valid(now) && s_pvt.s_acc_mms <= CFG_GNSS_MAX_SACC_MMS;
}
