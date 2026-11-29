#include "board.h"

#define PWM_TOP 2399u /* 48 MHz / 2400 = 20 kHz (нечуваемо) */

void motor_init(void)
{
    RCC->APBENR1 |= RCC_APBENR1_TIM3EN;
    (void)RCC->APBENR1;
    TIM3->PSC = 0;
    TIM3->ARR = PWM_TOP;
    TIM3->CCR3 = 0;
    TIM3->CCMR2 = (6u << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE; /* PWM mode 1 */
    TIM3->CCER = TIM_CCER_CC3E;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->CR1 = TIM_CR1_CEN;

    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~0xFu) | 1u;      /* PB0 AF1 */
    GPIOB->MODER = (GPIOB->MODER & ~3u) | 2u;
}

void motor_set(uint8_t duty_percent)
{
    if (duty_percent > 100u) duty_percent = 100u;
    TIM3->CCR3 = ((PWM_TOP + 1u) * duty_percent) / 100u;
}
