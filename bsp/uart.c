#include "board.h"

#define RX_SIZE 256u /* степен на 2 */

typedef struct {
    volatile uint16_t head, tail;
    volatile uint32_t errors;
    uint8_t buf[RX_SIZE];
} ring_t;

static ring_t s_rx[UART_COUNT];

static USART_TypeDef *regs(uart_id_t id) { return id == UART_LORA ? USART1 : USART2; }

void uart_init(uart_id_t id, uint32_t baud)
{
    USART_TypeDef *u = regs(id);
    IRQn_Type irq = id == UART_LORA ? USART1_IRQn : USART2_IRQn;

    if (id == UART_LORA) RCC->APBENR2 |= RCC_APBENR2_USART1EN;
    else                 RCC->APBENR1 |= RCC_APBENR1_USART2EN;
    (void)RCC->APBENR1;

    NVIC_DisableIRQ(irq);
    u->CR1 = 0;
    u->BRR = (BOARD_SYSCLK_HZ + baud / 2u) / baud;
    s_rx[id].head = s_rx[id].tail = 0;
    u->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    u->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE_RXFNEIE | USART_CR1_UE;
    NVIC_SetPriority(irq, 1);
    NVIC_EnableIRQ(irq);
}

static void irq_handler(uart_id_t id)
{
    USART_TypeDef *u = regs(id);
    ring_t *r = &s_rx[id];
    uint32_t isr = u->ISR;

    if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)) {
        u->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
        r->errors++;
    }
    if (isr & USART_ISR_RXNE_RXFNE) {
        uint8_t b = (uint8_t)u->RDR;
        uint16_t next = (uint16_t)((r->head + 1u) & (RX_SIZE - 1u));
        if (next != r->tail) { r->buf[r->head] = b; r->head = next; }
        else r->errors++;
    }
}

void USART1_IRQHandler(void) { irq_handler(UART_LORA); }
void USART2_IRQHandler(void) { irq_handler(UART_GNSS); }

bool uart_read(uart_id_t id, uint8_t *byte)
{
    ring_t *r = &s_rx[id];
    if (r->head == r->tail) return false;
    *byte = r->buf[r->tail];
    r->tail = (uint16_t)((r->tail + 1u) & (RX_SIZE - 1u));
    return true;
}

bool uart_write(uart_id_t id, const void *data, size_t len)
{
    USART_TypeDef *u = regs(id);
    const uint8_t *p = data;
    while (len--) {
        uint32_t t0 = millis();
        while (!(u->ISR & USART_ISR_TXE_TXFNF))
            if (millis() - t0 > 20u) return false;
        u->TDR = *p++;
    }
    uint32_t t0 = millis();
    while (!(u->ISR & USART_ISR_TC))
        if (millis() - t0 > 20u) return false;
    return true;
}

uint32_t uart_errors(uart_id_t id) { return s_rx[id].errors; }
