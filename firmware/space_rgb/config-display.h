// Include from the Sofle Vial keymap's config.h on both halves.
#pragma once

#define SPLIT_WPM_ENABLE
#define SPLIT_ACTIVITY_ENABLE
#define SPLIT_LAYER_STATE_ENABLE
#define SPLIT_OLED_ENABLE

// The OLED task uses keyboard activity, so clock updates cannot extend the timeout.
#define OLED_TIMEOUT 0
#define SOFLE_DISPLAY_IDLE_MS 60000
