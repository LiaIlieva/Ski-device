#include "safety.h"
#include "app_config.h"

void overspeed_init(overspeed_t *o, uint16_t limit)
{
    o->limit_cms = limit; o->timing = o->active = false; o->above_since = 0;
}

bool overspeed_set_limit(overspeed_t *o, uint16_t limit)
{
    if (limit < CFG_SPEED_LIMIT_MIN_CMS || limit > CFG_SPEED_LIMIT_MAX_CMS) return false;
    overspeed_init(o, limit);
    return true;
}

bool overspeed_update(overspeed_t *o, bool valid, uint32_t speed, uint32_t now)
{
    if (!valid) { o->timing = o->active = false; return false; }
    if (o->active) {
        if (speed + CFG_SPEED_HYSTERESIS_CMS < o->limit_cms) o->active = o->timing = false;
    } else if (speed > o->limit_cms) {
        if (!o->timing) { o->timing = true; o->above_since = now; }
        else if (now - o->above_since >= CFG_OVERSPEED_HOLD_MS) o->active = true;
    } else {
        o->timing = false;
    }
    return o->active;
}

static uint32_t isqrt32(uint32_t x)
{
    uint32_t r = 0, bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit) {
        if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return r;
}

uint16_t accel_magnitude_mg(const int16_t a[3])
{
    uint32_t sum = 0;
    for (int i = 0; i < 3; i++) sum += (uint32_t)((int32_t)a[i] * a[i]);
    return (uint16_t)((isqrt32(sum) * 1000u) / 2048u);
}

fall_event_t fall_update(fall_t *f, const int16_t acc[3], const int16_t gyr[3], uint32_t now)
{
    uint16_t mg = accel_magnitude_mg(acc);

    if (mg >= CFG_IMPACT_MG) {
        bool first = !f->armed;
        f->armed = true; f->still = false; f->impact_at = now;
        return first ? FALL_IMPACT : FALL_NONE;
    }
    if (!f->armed) return FALL_NONE;
    if (now - f->impact_at > CFG_FALL_WINDOW_MS) { f->armed = false; return FALL_NONE; }
    if (now - f->impact_at < CFG_FALL_SETTLE_MS) return FALL_NONE;

    bool quiet = mg + CFG_STILL_DEV_MG >= 1000u && mg <= 1000u + CFG_STILL_DEV_MG;
    for (int i = 0; i < 3; i++) {
        int32_t g = gyr[i] < 0 ? -(int32_t)gyr[i] : gyr[i];
        if (g * 10 > (int32_t)CFG_STILL_GYRO_DPS * 164) quiet = false;
    }
    if (!quiet) { f->still = false; return FALL_NONE; }
    if (!f->still) { f->still = true; f->still_since = now; return FALL_NONE; }
    if (now - f->still_since >= CFG_FALL_STILL_MS) {
        f->armed = f->still = false;
        return FALL_CONFIRMED;
    }
    return FALL_NONE;
}
