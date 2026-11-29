/* Неблокиращи вибрационни шаблони с приоритет. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {           /* по-голяма стойност = по-висок приоритет */
    HAPTIC_NONE = 0, HAPTIC_READY, HAPTIC_WEATHER, HAPTIC_OVERSPEED,
    HAPTIC_SLOW_DOWN, HAPTIC_COLLISION, HAPTIC_AVALANCHE, HAPTIC_COUNT
} haptic_t;

typedef struct {
    haptic_t current;
    uint32_t started, expires;
} haptics_t;

/* duration_ms е общата продължителност на тревогата. */
bool haptics_start(haptics_t *h, haptic_t kind, uint32_t duration_ms, uint32_t now);
void haptics_stop(haptics_t *h);
bool haptics_update(haptics_t *h, uint32_t now); /* true = моторът трябва да е включен */
