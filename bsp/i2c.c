#include "board.h"

#define I2C_TIMEOUT_MS 10u
/* 100 kHz при PCLK 48 MHz: PRESC=11, SCLDEL=4, SDADEL=2, SCLH=15, SCLL=19 */
#define I2C_TIMING 0xB0420F13u

static void short_delay(void) { for (volatile int i = 0; i < 100; i++) { } }

/* Ако slave държи SDA ниско (напр. след reset по средата на трансфер),
 * подаваме до 9 такта на SCL и STOP. */
static void bus_recover(void)
{
    uint32_t moder = GPIOB->MODER;
    GPIOB->BSRR = (1u << 6) | (1u << 7);
    GPIOB->MODER = (moder & ~((3u << 12) | (3u << 14))) | (1u << 12) | (1u << 14);
    for (int i = 0; i < 9 && !(GPIOB->IDR & (1u << 7)); i++) {
        GPIOB->BRR = 1u << 6;  short_delay();
        GPIOB->BSRR = 1u << 6; short_delay();
    }
    GPIOB->BRR = 1u << 7;  short_delay();
    GPIOB->BSRR = 1u << 7; short_delay();
    GPIOB->MODER = moder;
}

void i2c_init(void)
{
    RCC->APBENR1 |= RCC_APBENR1_I2C1EN;
    (void)RCC->APBENR1;
    I2C1->CR1 = 0;
    bus_recover();
    I2C1->TIMINGR = I2C_TIMING;
    I2C1->CR1 = I2C_CR1_PE;
}

static bool wait_flag(uint32_t flag)
{
    uint32_t t0 = millis();
    for (;;) {
        uint32_t isr = I2C1->ISR;
        if (isr & (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO)) return false;
        if (isr & flag) return true;
        if (millis() - t0 > I2C_TIMEOUT_MS) return false;
    }
}

static bool fail(void)
{
    i2c_init(); /* изчиства периферията и освобождава шината */
    return false;
}

static void start(uint8_t addr, size_t n, uint32_t extra)
{
    I2C1->CR2 = ((uint32_t)addr << 1) | ((uint32_t)n << I2C_CR2_NBYTES_Pos) | extra | I2C_CR2_START;
}

static bool finish(void)
{
    if (!wait_flag(I2C_ISR_STOPF)) return fail();
    I2C1->ICR = I2C_ICR_STOPCF;
    return true;
}

bool i2c_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len)
{
    if (len > 254u) return false;
    start(addr, len + 1u, I2C_CR2_AUTOEND);
    if (!wait_flag(I2C_ISR_TXIS)) return fail();
    I2C1->TXDR = reg;
    for (size_t i = 0; i < len; i++) {
        if (!wait_flag(I2C_ISR_TXIS)) return fail();
        I2C1->TXDR = data[i];
    }
    return finish();
}

bool i2c_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    if (len == 0u || len > 255u) return false;
    start(addr, 1u, 0u);
    if (!wait_flag(I2C_ISR_TXIS)) return fail();
    I2C1->TXDR = reg;
    if (!wait_flag(I2C_ISR_TC)) return fail();
    start(addr, len, I2C_CR2_RD_WRN | I2C_CR2_AUTOEND); /* repeated start */
    for (size_t i = 0; i < len; i++) {
        if (!wait_flag(I2C_ISR_RXNE)) return fail();
        data[i] = (uint8_t)I2C1->RXDR;
    }
    return finish();
}
