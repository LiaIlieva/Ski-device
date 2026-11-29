/* Всички настройки на приложението са тук. */
#pragma once

/* ---- Скорост (cm/s; 1667 = 60 km/h) ---- */
#define CFG_SPEED_LIMIT_CMS        1667u
#define CFG_SPEED_LIMIT_MIN_CMS     278u  /* 10 km/h  */
#define CFG_SPEED_LIMIT_MAX_CMS    4167u  /* 150 km/h */
#define CFG_SPEED_HYSTERESIS_CMS    139u  /* 5 km/h   */
#define CFG_OVERSPEED_HOLD_MS      2000u
#define CFG_OVERSPEED_REPEAT_MS    5000u

/* ---- Качество на GNSS ---- */
#define CFG_GNSS_MIN_SV               6u
#define CFG_GNSS_MAX_SACC_MMS      1500u
#define CFG_GNSS_MAX_HACC_MM      15000u
#define CFG_GNSS_STALE_MS          1500u
#define CFG_GNSS_RECONFIG_MS       5000u
#define CFG_GNSS_BAUD             38400u
#define CFG_GNSS_PERIOD_MS          200u  /* 5 Hz */

/* ---- Удар/падане (прагове за начална настройка; калибрирайте на терен) ---- */
#define CFG_IMPACT_MG              4000u
#define CFG_STILL_DEV_MG            250u
#define CFG_STILL_GYRO_DPS           30u
#define CFG_FALL_SETTLE_MS         1000u
#define CFG_FALL_STILL_MS          3000u
#define CFG_FALL_WINDOW_MS        10000u

/* ---- LoRaWAN ----
 * 16 B полезни данни при DR5 (SF7/125 kHz) = ~72 ms ефир.
 * 1% duty cycle => поне 7.2 s между пакетите. */
#define CFG_LORA_DR                   5u
#define CFG_LORA_MIN_GAP_MS        7500u
#define CFG_TELEMETRY_PERIOD_MS   10000u
#define CFG_TELEMETRY_NOFIX_MS    60000u
#define CFG_UPLINK_PORT               2u
#define CFG_DOWNLINK_PORT            10u

_Static_assert(CFG_LORA_DR == 5u, "При друг DR преизчислете CFG_LORA_MIN_GAP_MS");

/* ---- Мотор ---- */
#define CFG_MOTOR_DUTY_PERCENT       80u
