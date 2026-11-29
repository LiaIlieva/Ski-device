#include "board.h"

static volatile uint32_t s_ms;
uint32_t SystemCoreClock = BOARD_SYSCLK_HZ;

void SysTick_Handler(void) { s_ms++; }

void clock_init(void)
{
    /* Първо 1 wait state, после HSI48 без делител (след reset е HSI48/4). */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | FLASH_ACR_LATENCY_0;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_0) { }
    RCC->CR &= ~RCC_CR_HSIDIV;
    SysTick_Config(BOARD_SYSCLK_HZ / 1000u);
}

uint32_t millis(void) { return s_ms; }

void delay_ms(uint32_t ms)
{
    uint32_t start = millis();
    while ((millis() - start) <= ms) { __WFI(); }
}
