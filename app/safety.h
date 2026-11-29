/* Локална логика за безопасност. Не зависи от мрежата. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t limit_cms;
    uint32_t above_since;
    bool     timing, active;
} overspeed_t;

typedef enum { FALL_NONE, FALL_IMPACT, FALL_CONFIRMED } fall_event_t;

typedef struct {
    uint32_t impact_at, still_since;
    bool     armed, still;
} fall_t;

void overspeed_init(overspeed_t *o, uint16_t limit_cms);
bool overspeed_set_limit(overspeed_t *o, uint16_t limit_cms);
/* Връща true, докато превишаването е потвърдено. */
bool overspeed_update(overspeed_t *o, bool valid, uint32_t speed_cms, uint32_t now);

/* Суровите стойности: acc 2048 LSB/g, gyr 16.4 LSB/dps. */
fall_event_t fall_update(fall_t *f, const int16_t acc[3], const int16_t gyr[3], uint32_t now);
uint16_t accel_magnitude_mg(const int16_t acc[3]);
