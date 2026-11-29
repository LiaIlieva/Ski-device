#include "haptics.h"

typedef struct { uint16_t on_ms, off_ms; uint8_t pulses; uint16_t pause_ms; } pattern_t;

static const pattern_t P[HAPTIC_COUNT] = {
    [HAPTIC_READY]     = {  80, 100, 2, 2000 },
    [HAPTIC_WEATHER]   = { 400, 400, 2, 2000 },
    [HAPTIC_OVERSPEED] = { 200, 150, 2, 1000 },
    [HAPTIC_SLOW_DOWN] = { 300, 150, 3,  700 },
    [HAPTIC_COLLISION] = { 120,  80, 5,  200 },
    [HAPTIC_AVALANCHE] = { 800, 200, 3,  400 },
};

bool haptics_start(haptics_t *h, haptic_t kind, uint32_t duration, uint32_t now)
{
    if (kind <= HAPTIC_NONE || kind >= HAPTIC_COUNT || duration == 0) return false;
    bool running = h->current != HAPTIC_NONE && (int32_t)(h->expires - now) > 0;
    if (running && kind < h->current) return false;
    if (!running || kind != h->current) h->started = now;
    h->current = kind;
    h->expires = now + duration;
    return true;
}

void haptics_stop(haptics_t *h) { h->current = HAPTIC_NONE; }

bool haptics_update(haptics_t *h, uint32_t now)
{
    if (h->current == HAPTIC_NONE) return false;
    if ((int32_t)(h->expires - now) <= 0) { h->current = HAPTIC_NONE; return false; }
    const pattern_t *p = &P[h->current];
    uint32_t step = (uint32_t)p->on_ms + p->off_ms;
    uint32_t burst = step * p->pulses;
    uint32_t t = (now - h->started) % (burst + p->pause_ms);
    return t < burst && (t % step) < p->on_ms;
}
