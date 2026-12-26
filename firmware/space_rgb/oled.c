// Replaces keyboards/sofle/rev1/keymaps/vial/oled.c for the space display.
#ifdef OLED_ENABLE

#include "clock-report.h"
#include "sofle_space_assets.h"
#include "wpm.h"

#ifndef SOFLE_RIGHT_OLED_ROTATION
#    define SOFLE_RIGHT_OLED_ROTATION OLED_ROTATION_270
#endif

_Static_assert(SOFLE_PANEL_WIDTH == OLED_DISPLAY_HEIGHT && SOFLE_PANEL_HEIGHT == OLED_DISPLAY_WIDTH,
               "This portrait layout requires a 128x32 OLED.");

static uint8_t pixels[SOFLE_PANEL_WIDTH * SOFLE_PANEL_HEIGHT / 8];
static sofle_clock_time_t clock_time;
static bool clock_valid;

static void set_pixel(int16_t x, int16_t y, bool on) {
    if (x < 0 || x >= SOFLE_PANEL_WIDTH || y < 0 || y >= SOFLE_PANEL_HEIGHT) {
        return;
    }
    uint16_t index = x + (y / 8) * SOFLE_PANEL_WIDTH;
    uint8_t bit = 1u << (y % 8);
    if (on) {
        pixels[index] |= bit;
    } else {
        pixels[index] &= ~bit;
    }
}

static void render_pixels(void) {
    for (uint16_t i = 0; i < sizeof pixels; ++i) {
        oled_write_raw_byte((char)pixels[i], i);
    }
}

static const sofle_glyph_t *find_glyph(char letter) {
    for (uint8_t i = 0; i < sizeof sofle_font / sizeof sofle_font[0]; ++i) {
        if (sofle_font[i].letter == letter) {
            return &sofle_font[i];
        }
    }
    return &sofle_font[sizeof sofle_font / sizeof sofle_font[0] - 1];
}

static void draw_label(const char *text, uint8_t y, uint8_t scale) {
    int16_t width = -1;
    for (const char *c = text; *c; ++c) {
        width += find_glyph(*c)->width * scale + 1;
    }
    int16_t left = (SOFLE_PANEL_WIDTH - width) / 2;
    for (const char *c = text; *c; ++c) {
        const sofle_glyph_t *glyph = find_glyph(*c);
        for (uint8_t row = 0; row < sizeof glyph->rows; ++row) {
            for (uint8_t col = 0; col < glyph->width; ++col) {
                if (glyph->rows[row] & (1u << col)) {
                    for (uint8_t dy = 0; dy < scale; ++dy) {
                        for (uint8_t dx = 0; dx < scale; ++dx) {
                            set_pixel(left + col * scale + dx, y + row * scale + dy, true);
                        }
                    }
                }
            }
        }
        left += glyph->width * scale + 1;
    }
}

static void write_pair(char text[6], uint8_t first, uint8_t second, char divider) {
    text[0] = '0' + first / 10;
    text[1] = '0' + first % 10;
    text[2] = divider;
    text[3] = '0' + second / 10;
    text[4] = '0' + second % 10;
    text[5] = '\0';
}

static char *write_number(char *out, uint8_t number) {
    if (number >= 100) {
        *out++ = '0' + number / 100;
    }
    if (number >= 10) {
        *out++ = '0' + number / 10 % 10;
    }
    *out++ = '0' + number % 10;
    return out;
}

static void show_status(uint8_t wpm) {
    memset(pixels, 0, sizeof pixels);
    char value[8];
    write_pair(value, clock_time.hour, clock_time.minute, ':');
    draw_label(clock_valid ? value : "--:--", SOFLE_STATUS_CLOCK_Y, 2);
    write_pair(value, clock_time.day, clock_time.month, '/');
    draw_label(clock_valid ? value : "--/--", SOFLE_STATUS_DATE_Y, 1);

    for (uint8_t x = 3; x < SOFLE_PANEL_WIDTH - 3; ++x) {
        set_pixel(x, SOFLE_STATUS_DIVIDER_Y, true);
    }

    char layer[] = "CAM 00";
    *write_number(&layer[4], get_highest_layer(layer_state | default_layer_state)) = '\0';
    draw_label(layer, SOFLE_STATUS_LAYER_Y, 1);

    memcpy(write_number(value, wpm), " PPM", sizeof " PPM");
    draw_label(value, SOFLE_STATUS_WPM_Y, 1);
    render_pixels();
}

static void draw_tile(const void *bitmap, uint8_t stride, uint8_t height, int16_t left, int16_t top) {
    const char *tile = bitmap;
    for (uint8_t row = 0; row < height; ++row) {
        for (uint8_t col = 0; col < stride - 1; ++col) {
            set_pixel(left + col, top + row, tile[row * stride + col] == '#');
        }
    }
}

static void draw_space(uint8_t step, uint8_t wpm, bool engines) {
    memset(pixels, 0, sizeof pixels);
    for (uint8_t i = 0; i < sizeof sofle_stars / sizeof sofle_stars[0]; ++i) {
        uint8_t x = sofle_stars[i][0];
        uint8_t rate = sofle_stars[i][2];
        uint8_t y = (sofle_stars[i][1] + step * rate) % SOFLE_PANEL_HEIGHT;
        set_pixel(x, y, true);
        if (rate == 2 && y > 0 && y < SOFLE_PANEL_HEIGHT - 1) {
            set_pixel(x - 1, y, true);
            set_pixel(x + 1, y, true);
            set_pixel(x, y - 1, true);
            set_pixel(x, y + 1, true);
        }
        if (rate == 3) {
            uint8_t length = wpm >= 70 ? 3 : 1;
            for (uint8_t dy = 1; dy <= length; ++dy) {
                set_pixel(x, (y + dy) % SOFLE_PANEL_HEIGHT, true);
            }
        }
    }

    draw_tile(&sofle_ringed_planet, sizeof sofle_ringed_planet[0],
              sizeof sofle_ringed_planet / sizeof sofle_ringed_planet[0],
              12, (33 + step * 2) % 256 - 13);
    draw_tile(&sofle_moon, sizeof sofle_moon[0], sizeof sofle_moon / sizeof sofle_moon[0],
              1, (170 + step * 2) % 256 - 13);

    uint8_t cycle = step % 32;
    uint8_t ship_x = 7 + (cycle > 16 ? 32 - cycle : cycle) / 3;
    uint8_t ship_y = 89 - wpm / 10;
    uint8_t ship_height = sizeof sofle_ship / sizeof sofle_ship[0];
    draw_tile(&sofle_ship, sizeof sofle_ship[0], ship_height, ship_x, ship_y);
    if (engines) {
        uint8_t flame = 1 + wpm / 35 + step % 2;
        for (uint8_t dy = 0; dy < flame; ++dy) {
            set_pixel(ship_x + 4, ship_y + ship_height + dy, true);
            set_pixel(ship_x + 8, ship_y + ship_height + dy, true);
        }
    }
    render_pixels();
}

static void update_space(uint8_t wpm) {
    static bool displayed, stopped;
    static uint8_t step, last_speed;
    static uint32_t last_frame;

    if (wpm > SOFLE_SPACE_FAST_WPM) {
        wpm = SOFLE_SPACE_FAST_WPM;
    }
    bool idle = last_matrix_activity_elapsed() >= SOFLE_SPACE_IDLE_MS;
    uint16_t delay = SOFLE_SPACE_SLOW_FRAME_MS -
        (uint16_t)wpm * (SOFLE_SPACE_SLOW_FRAME_MS - SOFLE_SPACE_FAST_FRAME_MS) / SOFLE_SPACE_FAST_WPM;
    if (displayed && stopped == idle && (idle || timer_elapsed32(last_frame) < delay)) {
        return;
    }
    if (displayed && !idle) {
        step = (step + 1) % 128;
    }
    draw_space(step, idle ? last_speed : wpm, !idle);
    displayed = true;
    stopped = idle;
    last_speed = wpm;
    last_frame = timer_read32();
}

void raw_hid_receive_kb(uint8_t *data, uint8_t length) {
    if (length == 0) {
        return;
    }
    if (length != SOFLE_CLOCK_REPORT_SIZE || data[0] != SOFLE_CLOCK_COMMAND ||
        data[1] != SOFLE_CLOCK_MARKER || data[2] > 23 || data[3] > 59 ||
        data[4] < 1 || data[4] > 31 || data[5] < 1 || data[5] > 12) {
        data[0] = 0xff;
        return;
    }
    clock_time = (sofle_clock_time_t){data[2], data[3], data[4], data[5]};
    clock_valid = true;
    data[6] = SOFLE_CLOCK_ACK;
}

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    (void)rotation;
    return is_keyboard_left() ? OLED_ROTATION_270 : SOFLE_RIGHT_OLED_ROTATION;
}

bool oled_task_user(void) {
    if (is_keyboard_master()) {
        if (last_input_activity_elapsed() >= SOFLE_DISPLAY_IDLE_MS) {
            if (is_oled_on()) {
                oled_render_dirty(true);
                oled_off();
            }
            return false;
        }
        if (!is_oled_on()) {
            oled_on();
        }
    } else if (!is_oled_on()) {
        oled_render_dirty(true);
        oled_off();
        return false;
    }

    uint8_t wpm = get_current_wpm();
    if (is_keyboard_left()) {
        show_status(wpm);
    } else {
        update_space(wpm);
    }
    return false;
}

#endif
