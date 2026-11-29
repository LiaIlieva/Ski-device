/* Чист парсер на редовете от RAK3172 (RUI3). */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RAK_MAX_DOWNLINK 16u

typedef enum {
    RAK_LINE_OTHER, RAK_LINE_OK, RAK_LINE_ERROR, RAK_LINE_BUSY, RAK_LINE_NOT_JOINED,
    RAK_LINE_JOINED, RAK_LINE_JOIN_FAILED, RAK_LINE_TX_DONE, RAK_LINE_DOWNLINK
} rak_line_t;

typedef struct { uint8_t port, len, data[RAK_MAX_DOWNLINK]; } rak_downlink_t;

rak_line_t rak_parse_line(const char *line, rak_downlink_t *dl);
void rak_hex_encode(const uint8_t *in, size_t n, char *out); /* out >= 2n+1 */
