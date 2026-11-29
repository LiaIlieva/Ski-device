// IMU: bmi270
#include "bmi270.h"
#include "bmi270_config.h"
#include "board.h"

#define ADDR              0x68u  /* SDO -> GND */
#define REG_CHIP_ID       0x00u
#define REG_DATA_ACC      0x0Cu
#define REG_INT_STATUS    0x21u
#define REG_ACC_CONF      0x40u
#define REG_ACC_RANGE     0x41u
#define REG_GYR_CONF      0x42u
#define REG_GYR_RANGE     0x43u
#define REG_INIT_CTRL     0x59u
#define REG_INIT_ADDR_0   0x5Bu
#define REG_INIT_DATA     0x5Eu
#define REG_PWR_CONF      0x7Cu
#define REG_PWR_CTRL      0x7Du
#define REG_CMD           0x7Eu
#define CHUNK             32u

static bool wr(uint8_t reg, uint8_t value)
{
    bool ok = i2c_write(ADDR, reg, &value, 1);
    delay_ms(1);
    return ok;
}

static bool upload_config(void)
{
    for (uint32_t off = 0; off < BMI270_CONFIG_SIZE; off += CHUNK) {
        uint32_t word = off / 2u;
        uint8_t a[2] = { (uint8_t)(word & 0x0Fu), (uint8_t)(word >> 4) };
        if (!i2c_write(ADDR, REG_INIT_ADDR_0, a, 2)) return false;
        if (!i2c_write(ADDR, REG_INIT_DATA, &bmi270_config_file[off], CHUNK)) return false;
        watchdog_kick();
    }
    return true;
}

bool bmi270_init(void)
{
    uint8_t id = 0, status = 0;
    delay_ms(2);
    if (!i2c_read(ADDR, REG_CHIP_ID, &id, 1) || id != 0x24u) return false;
    if (!wr(REG_CMD, 0xB6u)) return false;             /* soft reset */
    delay_ms(2);
    if (!wr(REG_PWR_CONF, 0x00u)) return false;        /* изключи adv. power save */
    if (!wr(REG_INIT_CTRL, 0x00u)) return false;
    if (!upload_config()) return false;
    if (!wr(REG_INIT_CTRL, 0x01u)) return false;
    delay_ms(30);
    if (!i2c_read(ADDR, REG_INT_STATUS, &status, 1) || (status & 0x0Fu) != 0x01u) return false;

    return wr(REG_PWR_CTRL, 0x0Eu)      /* acc + gyr + temp */
        && wr(REG_ACC_CONF, 0xA8u)      /* 100 Hz, performance */
        && wr(REG_ACC_RANGE, 0x03u)     /* ±16 g */
        && wr(REG_GYR_CONF, 0xA9u)      /* 200 Hz, performance */
        && wr(REG_GYR_RANGE, 0x00u);    /* ±2000 dps */
}

bool bmi270_read(imu_sample_t *s)
{
    uint8_t d[12];
    if (!i2c_read(ADDR, REG_DATA_ACC, d, sizeof d)) return false;
    for (int i = 0; i < 3; i++) {
        s->acc[i] = (int16_t)(d[2 * i]     | ((uint16_t)d[2 * i + 1] << 8));
        s->gyr[i] = (int16_t)(d[6 + 2 * i] | ((uint16_t)d[7 + 2 * i] << 8));
    }
    return true;
}
