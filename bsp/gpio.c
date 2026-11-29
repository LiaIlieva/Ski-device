#include "board.h"

/* mode: 0 вход, 1 изход, 2 alternate, 3 analog */
static void pin_cfg(GPIO_TypeDef *p, unsigned pin, unsigned mode, unsigned af,
                    unsigned pull, bool open_drain)
{
    p->AFR[pin >> 3] = (p->AFR[pin >> 3] & ~(0xFu << ((pin & 7u) * 4u))) | (af << ((pin & 7u) * 4u));
    p->PUPDR = (p->PUPDR & ~(3u << (pin * 2u))) | (pull << (pin * 2u));
    if (open_drain) p->OTYPER |= 1u << pin;
    else            p->OTYPER &= ~(1u << pin);
    p->MODER = (p->MODER & ~(3u << (pin * 2u))) | (mode << (pin * 2u));
}

void gpio_init(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOBEN;
    (void)RCC->IOPENR;

    pin_cfg(GPIOA, 2,  2, 1, 0, false);  /* USART2_TX */
    pin_cfg(GPIOA, 3,  2, 1, 1, false);  /* USART2_RX, pull-up */
    pin_cfg(GPIOA, 9,  2, 1, 0, false);  /* USART1_TX */
    pin_cfg(GPIOA, 10, 2, 1, 1, false);  /* USART1_RX, pull-up */
    pin_cfg(GPIOB, 6,  2, 6, 0, true);   /* I2C1_SCL */
    pin_cfg(GPIOB, 7,  2, 6, 0, true);   /* I2C1_SDA */
    pin_cfg(GPIOB, 1,  0, 0, 2, false);  /* INT1: вход, pull-down */
    /* PB0 се настройва в motor_init(), след като PWM е на 0%. */
}
