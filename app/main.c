#include "app.h"
#include "board.h"

int main(void)
{
    clock_init();
    gpio_init();
    motor_init();      /* първо: моторът е гарантирано изключен */
    watchdog_init();
    i2c_init();
    app_init();

    for (;;) {
        watchdog_kick();
        app_step(millis());
        __WFI();       /* спи до SysTick (1 ms) или UART прекъсване */
    }
}
