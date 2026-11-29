#include "rak_parse.h"
#include <string.h>

static bool starts(const char *s, const char *prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static int nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Последните две ':' полета са <port>:<hex>. Покрива
 * "+EVT:RX_1:-70:8:UNICAST:10:0101..." и по-стария вид "+EVT:10:0101...". */
static bool parse_downlink(const char *s, rak_downlink_t *dl)
{
    const char *hex = strrchr(s, ':');
    if (!hex || hex == s) return false;
    const char *p = hex - 1;
    while (p > s && *p != ':') p--;
    if (*p != ':') return false;

    unsigned port = 0;
    const char *q = p + 1;
    if (q == hex) return false;
    for (; q < hex; q++) {
        if (*q < '0' || *q > '9') return false;
        port = port * 10u + (unsigned)(*q - '0');
        if (port > 233u) return false;
    }
    hex++;
    size_t n = strlen(hex);
    if (n == 0 || (n & 1u) || n / 2u > RAK_MAX_DOWNLINK) return false;
    for (size_t i = 0; i < n / 2u; i++) {
        int h = nibble(hex[2 * i]), l = nibble(hex[2 * i + 1]);
        if (h < 0 || l < 0) return false;
        dl->data[i] = (uint8_t)((h << 4) | l);
    }
    dl->port = (uint8_t)port;
    dl->len = (uint8_t)(n / 2u);
    return true;
}

rak_line_t rak_parse_line(const char *s, rak_downlink_t *dl)
{
    if (strcmp(s, "OK") == 0) return RAK_LINE_OK;
    if (starts(s, "AT_BUSY")) return RAK_LINE_BUSY;
    if (starts(s, "AT_NO_NETWORK_JOINED")) return RAK_LINE_NOT_JOINED;
    if (starts(s, "AT_")) return RAK_LINE_ERROR;
    if (starts(s, "+EVT:")) {
        const char *e = s + 5;
        if (strcmp(e, "JOINED") == 0) return RAK_LINE_JOINED;
        if (starts(e, "JOIN FAILED") || starts(e, "JOIN_FAILED")) return RAK_LINE_JOIN_FAILED;
        if (starts(e, "TX_DONE") || starts(e, "SEND_CONFIRMED")) return RAK_LINE_TX_DONE;
        if (starts(e, "RXP2P")) return RAK_LINE_OTHER;
        if (parse_downlink(s, dl)) return RAK_LINE_DOWNLINK;
    }
    return RAK_LINE_OTHER;
}

void rak_hex_encode(const uint8_t *in, size_t n, char *out)
{
    static const char d[] = "0123456789ABCDEF";
    for (size_t i = 0; i < n; i++) { *out++ = d[in[i] >> 4]; *out++ = d[in[i] & 15u]; }
    *out = '\0';
}
