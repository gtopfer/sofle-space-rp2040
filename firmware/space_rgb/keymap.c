#include QMK_KEYBOARD_H
#include "oled.c"
#include "lighting.c"

// Each layer uses QMK matrix order: rows 0–4 left, rows 5–9 right.
// Raw codes keep the exact compound actions read from the working Vial layout.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = {
        { KC_ESCAPE, KC_1, KC_2, KC_3, KC_4, KC_5 },
        { KC_GRAVE, KC_Q, KC_W, KC_E, KC_R, KC_T },
        { KC_TAB, KC_A, KC_S, KC_D, KC_F, KC_G },
        { KC_LEFT_SHIFT, KC_Z, KC_X, KC_C, KC_V, KC_B },
        { KC_LEFT_CTRL, KC_LEFT_ALT, KC_RIGHT_GUI, 0x5221, KC_ENTER, SOFLE_RGB_RANDOM },
        { KC_EQUAL, KC_0, KC_9, KC_8, KC_7, KC_6 },
        { KC_DELETE, KC_P, KC_O, KC_I, KC_U, KC_Y },
        { KC_QUOTE, KC_SEMICOLON, KC_L, KC_K, KC_J, KC_H },
        { KC_BACKSLASH, KC_SLASH, KC_DOT, KC_COMMA, KC_M, KC_N },
        { KC_RIGHT_BRACKET, KC_LEFT_BRACKET, KC_MINUS, KC_BACKSPACE, KC_SPACE, KC_MUTE },
    },
    [1] = {
        { KC_NO, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5 },
        { KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO },
        { KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO },
        { KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO },
        { KC_NO, KC_NO, KC_NO, KC_TRNS, KC_NO, KC_NO },
        { KC_NO, KC_F10, KC_F9, KC_F8, KC_F7, KC_F6 },
        { KC_NO, KC_NO, KC_NO, KC_NO, KC_UP, KC_NO },
        { KC_NO, KC_NO, KC_NO, KC_RIGHT, KC_DOWN, KC_LEFT },
        { KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO },
        { KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_MPLY },
    },
    [2] = {
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
    },
    [3] = {
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
        { KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS },
    },
};

const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(UG_VALD, UG_VALU), ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(0x012d, 0x012e), ENCODER_CCW_CW(KC_NO, KC_NO) },
    [2] = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS), ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [3] = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS), ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
};
