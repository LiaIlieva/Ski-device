#include "board.h"

/* IWDG от LSI (~32 kHz) / 64, reload 2000 => ~4 s */
void watchdog_init(void)
{
    IWDG->KR = 0xCCCCu;
    IWDG->KR = 0x5555u;
    IWDG->PR = 4u;
    IWDG->RLR = 2000u;
    for (uint32_t i = 0; IWDG->SR != 0u && i < 1000000u; i++) { }
    IWDG->KR = 0xAAAAu;
}

void watchdog_kick(void) { IWDG->KR = 0xAAAAu; }
