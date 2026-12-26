#pragma once

#include <stdint.h>

enum {
    SOFLE_CLOCK_REPORT_SIZE = 32,
    SOFLE_CLOCK_COMMAND = 0xf1,
    SOFLE_CLOCK_MARKER = 0x53,
    SOFLE_CLOCK_ACK = 0x01,
};

typedef struct {
    uint8_t hour;
    uint8_t minute;
    uint8_t day;
    uint8_t month;
} sofle_clock_time_t;
