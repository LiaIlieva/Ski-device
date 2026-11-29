/* Свързва драйверите с логиката. Кооперативен цикъл без блокиране
 * (изключение: инициализацията на IMU/GNSS при повторен опит). */
#include "app.h"
#include "app_config.h"
#include "board.h"
#include "bmi270.h"
#include "gnss.h"
#include "haptics.h"
#include "protocol.h"
#include "rak3172.h"
#include "safety.h"

#define IMU_PERIOD_MS      10u
#define IMU_RETRY_MS    30000u
#define IMU_MAX_ERRORS     20u
#define FALL_REPEATS        3u  /* uplink без ACK: повтаряме критичното събитие */

static struct {
    overspeed_t overspeed;
    fall_t      fall;
    haptics_t   haptics;
    bool        imu_ok, was_joined, overspeed_active;
    unsigned    imu_errors;
    uint32_t    imu_next, imu_retry, last_report, last_buzz;
    uint8_t     seq;
    uint8_t     events;       /* задържани, докато не се изпратят */
    uint8_t     urgent;       /* събития, чакащи извънреден пакет */
    uint8_t     fall_repeats;
    uint16_t    peak_mg;
    uint8_t     last_alert_id, last_alert_cmd;
    uint32_t    last_alert_at;
    bool        have_alert;
} s;

void app_init(void)
{
    overspeed_init(&s.overspeed, CFG_SPEED_LIMIT_CMS);
    s.imu_ok = bmi270_init();
    watchdog_kick();
    gnss_init(millis());
    rak_init(millis());
    s.imu_next = s.last_report = s.imu_retry = millis();
}

static void raise_event(uint8_t flag)
{
    s.events |= flag;
    s.urgent |= flag;
}

static void imu_task(uint32_t now)
{
    if (!s.imu_ok) {
        if (now - s.imu_retry >= IMU_RETRY_MS) {
            s.imu_retry = now;
            i2c_init();
            s.imu_ok = bmi270_init();
            s.imu_errors = 0;
            s.imu_next = millis();
        }
        return;
    }
    if ((int32_t)(now - s.imu_next) < 0) return;
    s.imu_next = now + IMU_PERIOD_MS;

    imu_sample_t m;
    if (!bmi270_read(&m)) {
        if (++s.imu_errors >= IMU_MAX_ERRORS) { s.imu_ok = false; s.imu_retry = now; }
        return;
    }
    s.imu_errors = 0;
    uint16_t mg = accel_magnitude_mg(m.acc);
    if (mg > s.peak_mg) s.peak_mg = mg;

    fall_event_t ev = fall_update(&s.fall, m.acc, m.gyr, now);
    if (ev == FALL_IMPACT)    raise_event(FLAG_IMPACT);
    if (ev == FALL_CONFIRMED) {
        s.fall_repeats = FALL_REPEATS;
        raise_event(FLAG_FALL);
    }
}

/* Работи изцяло на устройството -> реакция без LoRaWAN закъснение. */
static void speed_task(uint32_t now)
{
    bool valid = gnss_speed_valid(now);
    uint32_t cms = gnss_last()->speed_mms / 10u;
    bool active = overspeed_update(&s.overspeed, valid, cms, now);

    if (active && (!s.overspeed_active || now - s.last_buzz >= CFG_OVERSPEED_REPEAT_MS)) {
        if (haptics_start(&s.haptics, HAPTIC_OVERSPEED, 1500u, now)) s.last_buzz = now;
    }
    if (active && !s.overspeed_active) raise_event(FLAG_OVERSPEED);
    s.overspeed_active = active;
}

static void handle_downlink(const rak_downlink_t *dl, uint32_t now)
{
    downlink_cmd_t c;
    if (dl->port != CFG_DOWNLINK_PORT || !proto_decode_downlink(dl->data, dl->len, &c)) return;

    if (c.cmd == CMD_SET_LIMIT) {
        (void)overspeed_set_limit(&s.overspeed, c.limit_cms); /* до следващ reset */
        return;
    }
    if (!proto_is_fresh(&c, gnss_alive(now) && gnss_last()->fix_ok, gnss_last()->itow_ms))
        return; /* остаряла тревога е по-лоша от никаква */
    if (c.cmd == CMD_CANCEL) {
        if (s.have_alert && c.alert_id == s.last_alert_id) haptics_stop(&s.haptics);
        return;
    }
    /* Дубликат: същият id и команда в рамките на 5 минути. */
    if (s.have_alert && c.alert_id == s.last_alert_id && (uint8_t)c.cmd == s.last_alert_cmd
        && now - s.last_alert_at < 300000u)
        return;

    haptic_t kind = c.cmd == CMD_COLLISION ? HAPTIC_COLLISION
                  : c.cmd == CMD_AVALANCHE ? HAPTIC_AVALANCHE
                  : c.cmd == CMD_WEATHER   ? HAPTIC_WEATHER
                                           : HAPTIC_SLOW_DOWN;
    uint32_t seconds = c.ttl_s < 10u ? c.ttl_s : 10u;
    if (haptics_start(&s.haptics, kind, seconds * 1000u, now)) {
        s.have_alert = true;
        s.last_alert_id = c.alert_id;
        s.last_alert_cmd = (uint8_t)c.cmd;
        s.last_alert_at = now;
    }
}

static void telemetry_task(uint32_t now)
{
    if (!rak_can_send(now)) return;
    bool pos = gnss_position_valid(now);
    uint32_t period = pos ? CFG_TELEMETRY_PERIOD_MS : CFG_TELEMETRY_NOFIX_MS;
    if (!s.urgent && now - s.last_report < period) return;

    const gnss_pvt_t *g = gnss_last();
    telemetry_t t = {0};
    t.flags = s.events;
    if (pos) {
        t.flags |= FLAG_POS_VALID;
        t.lat_e7 = g->lat_e7;
        t.lon_e7 = g->lon_e7;
        t.heading_deg = (uint16_t)(((g->heading_e5 / 100000) % 360 + 360) % 360);
    }
    if (gnss_speed_valid(now)) {
        uint32_t cms = g->speed_mms / 10u;
        t.flags |= FLAG_SPEED_VALID;
        t.speed_cms = (uint16_t)(cms > 0xFFFFu ? 0xFFFFu : cms);
    }
    if (s.overspeed_active) t.flags |= FLAG_OVERSPEED;
    if (!s.imu_ok)          t.flags |= FLAG_IMU_FAULT;
    if (!gnss_alive(now))   t.flags |= FLAG_GNSS_FAULT;
    t.num_sv = gnss_alive(now) ? g->num_sv : 0u;
    t.seq = s.seq;
    t.peak_mg = s.peak_mg;

    uint8_t payload[PROTO_UPLINK_LEN];
    proto_encode_uplink(&t, payload);
    if (rak_send(CFG_UPLINK_PORT, payload, sizeof payload, now)) {
        /* Без потвърждение от мрежата: пакетът може да се изгуби. */
        s.seq++;
        s.events = s.urgent = 0;
        if (s.fall_repeats && (t.flags & FLAG_FALL) && --s.fall_repeats)
            raise_event(FLAG_FALL);
        s.peak_mg = 0;
        s.last_report = now;
    }
}

void app_step(uint32_t now)
{
    (void)gnss_poll(now);
    now = millis();           /* gnss_poll може да е преконфигурирал */
    imu_task(now);
    now = millis();
    speed_task(now);

    rak_poll(now);
    rak_downlink_t dl;
    if (rak_take_downlink(&dl)) handle_downlink(&dl, now);

    bool joined = rak_is_joined();
    if (joined && !s.was_joined) (void)haptics_start(&s.haptics, HAPTIC_READY, 500u, now);
    s.was_joined = joined;

    telemetry_task(now);
    motor_set(haptics_update(&s.haptics, now) ? CFG_MOTOR_DUTY_PERCENT : 0u);
}
