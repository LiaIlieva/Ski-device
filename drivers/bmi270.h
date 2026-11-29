#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int16_t acc[3];  /* ±16 g:      2048 LSB/g    */
    int16_t gyr[3];  /* ±2000 dps:  ~16.4 LSB/dps */
} imu_sample_t;

bool bmi270_init(void);                 /* ~1 s: качва 8 KB конфигурация */
bool bmi270_read(imu_sample_t *sample);
