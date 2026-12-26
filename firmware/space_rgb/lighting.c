// RGBLight controls for the Sofle Vial keymap.
#include <stdlib.h>

#include "rgblight.h"

enum sofle_lighting_keycodes {
    SOFLE_RGB_RANDOM = QK_USER,
};

static bool lighting_idle;

static void wake_lighting(void) {
    if (lighting_idle) {
        rgblight_wakeup();
        lighting_idle = false;
    }
}

static void random_lighting_effect(void) {
    static const uint8_t effects[] = {
        RGBLIGHT_MODE_STATIC_LIGHT,
        RGBLIGHT_MODE_BREATHING,
        RGBLIGHT_MODE_RAINBOW_MOOD,
        RGBLIGHT_MODE_RAINBOW_SWIRL,
        RGBLIGHT_MODE_SNAKE,
        RGBLIGHT_MODE_KNIGHT,
        RGBLIGHT_MODE_STATIC_GRADIENT,
        RGBLIGHT_MODE_TWINKLE,
    };
    const uint8_t count = sizeof effects / sizeof effects[0];
    const uint8_t current = rgblight_get_mode();
    uint8_t current_index = 0;
    while (current_index < count && effects[current_index] != current) {
        current_index++;
    }

    static bool seeded;
    if (!seeded) {
        srand(timer_read32());
        seeded = true;
    }
    uint8_t choice = rand() % (current_index < count ? count - 1 : count);
    if (choice >= current_index) {
        choice++;
    }
    if (!rgblight_is_enabled()) {
        rgblight_enable_noeeprom();
    }
    rgblight_mode(effects[choice]);
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        wake_lighting();
        if (keycode == SOFLE_RGB_RANDOM) {
            random_lighting_effect();
        }
    }
    return keycode != SOFLE_RGB_RANDOM;
}

void housekeeping_task_user(void) {
    if (!is_keyboard_master()) {
        return;
    }
    if (last_input_activity_elapsed() >= SOFLE_DISPLAY_IDLE_MS) {
        if (!lighting_idle) {
            rgblight_suspend();
            lighting_idle = true;
        }
    } else {
        wake_lighting();
    }
}
