// LoraWan module: rak3172
#include "rak3172.h"
#include "app_config.h"
#include "board.h"
#include <string.h>

#ifdef PROVISION_KEYS
#include "lora_credentials.h"
#endif

#define CMD_TIMEOUT_MS      3000u
#define JOIN_TIMEOUT_MS    60000u
#define TX_TIMEOUT_MS      15000u
#define BOOT_WAIT_MS        2000u
#define MODE_REBOOT_MS      3000u
#define BACKOFF_MIN_MS     30000u
#define BACKOFF_MAX_MS    300000u
#define MAX_FAILS              3u

#define STR_(x) #x
#define STR(x) STR_(x)

static const char *const SETUP[] = {
    "AT",
    "AT+NWM=1",                  /* LoRaWAN (при смяна модулът се рестартира) */
    "AT+NJM=1",                  /* OTAA */
    "AT+BAND=4",                 /* EU868 */
#ifdef PROVISION_KEYS
    "AT+APPEUI=" LORA_JOIN_EUI,
    "AT+APPKEY=" LORA_APP_KEY,
#endif
    "AT+CFM=0",
    "AT+ADR=0",                  /* подвижен обект: фиксиран DR */
    "AT+DR=" STR(5),
    "AT+CLASS=C",                /* downlink без да чака uplink */
};
#define SETUP_COUNT (sizeof SETUP / sizeof SETUP[0])
_Static_assert(CFG_LORA_DR == 5u, "синхронизирайте AT+DR");

typedef enum { ST_BOOT, ST_SETUP, ST_WAIT_OK, ST_JOIN, ST_JOINING,
               ST_BACKOFF, ST_READY, ST_SENDING } state_t;

static state_t        s_state;
static uint32_t       s_since, s_wait, s_backoff, s_last_tx;
static unsigned       s_step, s_fails;
static char           s_line[96];
static size_t         s_len;
static bool           s_overflow, s_sent_once, s_have_dl;
static rak_downlink_t s_dl;

static void go(state_t st, uint32_t now, uint32_t wait)
{
    s_state = st; s_since = now; s_wait = wait;
}

static void command(const char *cmd)
{
    (void)uart_write(UART_LORA, cmd, strlen(cmd));
    (void)uart_write(UART_LORA, "\r\n", 2);
}

static void restart(uint32_t now)
{
    s_step = 0; s_fails = 0;
    go(ST_BOOT, now, BOOT_WAIT_MS);
}

/* Повтаря с изчакване; след MAX_FAILS започва отначало. */
static void setup_failed(uint32_t now)
{
    if (++s_fails >= MAX_FAILS) restart(now);
    else go(ST_BOOT, now, BOOT_WAIT_MS);
}

static void join_failed(uint32_t now)
{
    go(ST_BACKOFF, now, s_backoff);
    s_backoff = s_backoff * 2u > BACKOFF_MAX_MS ? BACKOFF_MAX_MS : s_backoff * 2u;
}

static void on_line(rak_line_t type, uint32_t now)
{
    switch (type) {
    case RAK_LINE_OK:
        if (s_state == ST_WAIT_OK) {
            bool mode_change = s_step == 1u;
            s_step++; s_fails = 0;
            go(ST_SETUP, now, mode_change ? MODE_REBOOT_MS : 100u);
        }
        break;
    case RAK_LINE_ERROR:
    case RAK_LINE_BUSY:
        if (s_state == ST_WAIT_OK) setup_failed(now);
        else if (s_state == ST_JOINING) join_failed(now);
        else if (s_state == ST_SENDING) go(ST_READY, now, 0);
        break;
    case RAK_LINE_JOINED:
        s_backoff = BACKOFF_MIN_MS; s_fails = 0;
        go(ST_READY, now, 0);
        break;
    case RAK_LINE_JOIN_FAILED:
        if (s_state == ST_JOINING) join_failed(now);
        break;
    case RAK_LINE_NOT_JOINED:
        join_failed(now);
        break;
    case RAK_LINE_TX_DONE:
        if (s_state == ST_SENDING) { s_fails = 0; go(ST_READY, now, 0); }
        break;
    case RAK_LINE_DOWNLINK:
    case RAK_LINE_OTHER:
    default:
        break;
    }
}

static void read_lines(uint32_t now)
{
    uint8_t b;
    for (int i = 0; i < 256 && uart_read(UART_LORA, &b); i++) {
        if (b == '\r' || b == '\n') {
            if (s_len && !s_overflow) {
                rak_downlink_t dl;
                s_line[s_len] = '\0';
                rak_line_t t = rak_parse_line(s_line, &dl);
                if (t == RAK_LINE_DOWNLINK) { s_dl = dl; s_have_dl = true; }
                on_line(t, now);
            }
            s_len = 0; s_overflow = false;
            if (s_have_dl) return; /* приложението го взема преди следващия ред */
        } else if (s_len < sizeof s_line - 1u) {
            s_line[s_len++] = (char)b;
        } else {
            s_overflow = true;
        }
    }
}

void rak_init(uint32_t now)
{
    uart_init(UART_LORA, 115200u);
    s_backoff = BACKOFF_MIN_MS;
    restart(now);
}

void rak_poll(uint32_t now)
{
    read_lines(now);
    uint32_t elapsed = now - s_since;

    switch (s_state) {
    case ST_BOOT:
        if (elapsed >= s_wait) { s_step = 0; go(ST_SETUP, now, 0); }
        break;
    case ST_SETUP:
        if (elapsed < s_wait) break;
        if (s_step >= SETUP_COUNT) { go(ST_JOIN, now, 0); break; }
        command(SETUP[s_step]);
        go(ST_WAIT_OK, now, CMD_TIMEOUT_MS);
        break;
    case ST_WAIT_OK:
        if (elapsed >= s_wait) setup_failed(now);
        break;
    case ST_JOIN:
        command("AT+JOIN=1:0:10:3");
        go(ST_JOINING, now, JOIN_TIMEOUT_MS);
        break;
    case ST_JOINING:
        if (elapsed >= s_wait) join_failed(now);
        break;
    case ST_BACKOFF:
        if (elapsed >= s_wait) {
            if (++s_fails >= MAX_FAILS) restart(now);
            else go(ST_JOIN, now, 0);
        }
        break;
    case ST_SENDING:
        if (elapsed >= s_wait) {
            if (++s_fails >= MAX_FAILS) restart(now);
            else go(ST_READY, now, 0);
        }
        break;
    case ST_READY:
    default:
        break;
    }
}

bool rak_is_joined(void) { return s_state == ST_READY || s_state == ST_SENDING; }

bool rak_can_send(uint32_t now)
{
    return s_state == ST_READY && (!s_sent_once || now - s_last_tx >= CFG_LORA_MIN_GAP_MS);
}

bool rak_send(uint8_t port, const uint8_t *data, size_t len, uint32_t now)
{
    char cmd[16 + 64 + 1] = "AT+SEND=";
    if (!rak_can_send(now) || len == 0 || len > 32u || port == 0 || port > 99u) return false;
    size_t n = 8;
    if (port >= 10u) cmd[n++] = (char)('0' + port / 10u);
    cmd[n++] = (char)('0' + port % 10u);
    cmd[n++] = ':';
    rak_hex_encode(data, len, &cmd[n]);
    command(cmd);
    s_last_tx = now; s_sent_once = true;
    go(ST_SENDING, now, TX_TIMEOUT_MS);
    return true;
}

bool rak_take_downlink(rak_downlink_t *out)
{
    if (!s_have_dl) return false;
    *out = s_dl;
    s_have_dl = false;
    return true;
}
