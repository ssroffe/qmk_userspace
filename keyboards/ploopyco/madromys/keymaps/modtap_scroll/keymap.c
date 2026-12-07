/* Copyright 2023 Colin Lam (Ploopy Corporation)
 * Copyright 2020 Christopher Courtney, aka Drashna Jael're  (@drashna) <drashna@live.com>
 * Copyright 2019 Sunjun Kim
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include QMK_KEYBOARD_H

#include "os_detection.h"
#include "pointing_device_gestures.h"

enum {
    TD_DS,
};
enum {
    TD_TAB_CLOSE,
    WIN_TAB,
    TD_BACK_FWD,
};

// Combos
enum my_keycodes {
    PKC_TD_DRAG_SCRL = SAFE_RANGE,
    PKC_GESTURE,
};
const uint16_t PROGMEM gestures[] = {MS_BTN1, MS_BTN3, COMBO_END};

combo_t key_combos[] = {
    COMBO(gestures, PKC_GESTURE),
};

const uint16_t PROGMEM pointing_device_gestures[NUM_GESTURE_DIRECTIONS] = GESTURES_CARDINAL_AND_ORDINAL_DIRECTIONS(KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO, KC_NO);

tap_dance_action_t tap_dance_actions[] = {
    [TD_TAB_CLOSE] = ACTION_TAP_DANCE_DOUBLE(LCTL(KC_W), LSFT(LCTL(KC_T))),
    [WIN_TAB]      = ACTION_TAP_DANCE_DOUBLE(MS_BTN5, LGUI(KC_TAB)),
    [TD_BACK_FWD]  = ACTION_TAP_DANCE_DOUBLE(MS_BTN4, MS_BTN5),
};

static uint16_t drag_scroll_timer   = 0;
static bool     drag_scroll_latched = false;

static void update_drag_scroll_state(bool enabled) {
    set_drag_scroll(enabled);
}

void pointing_device_gestures_trigger(uint8_t direction) {
    /* Directions are numbered off 0-7, starting with east. */
    switch (direction) {
        case 0: /* East, Next Virtual Desktop. */
            /* On Windows, send CTRL + LGUI + RIGHT. */
            if (detected_host_os() == OS_WINDOWS) {
                tap_code16(LCG(KC_RIGHT));
            }
            /* On Linux, send CTRL + ALT + RIGHT. */
            else if (detected_host_os() == OS_LINUX) {
                tap_code16(LCA(KC_RIGHT));
            }
            /* On MacOs, send Control + RIGHT. */
            else {
                tap_code16(LCTL(KC_RIGHT));
            }
            break;
        case 1: /* South-East, Paste. */
            if (detected_host_os() == OS_WINDOWS || detected_host_os() == OS_LINUX) {
                tap_code16(C(KC_V));
            } else {
                tap_code16(G(KC_V));
            }
            break;
        case 2: /* South, Copy. */
            if (detected_host_os() == OS_WINDOWS || detected_host_os() == OS_LINUX) {
                tap_code16(C(KC_C));
            } else {
                tap_code16(G(KC_C));
            }
            break;
        case 3: /* South-West, Cut. */
            if (detected_host_os() == OS_WINDOWS || detected_host_os() == OS_LINUX) {
                tap_code16(C(KC_X));
            } else {
                tap_code16(G(KC_X));
            }
            break;
        case 4: /* West, Previous Virtual Desktop. */
            /* On Windows, send CTRL + LGUI + LEFT. */
            if (detected_host_os() == OS_WINDOWS) {
                tap_code16(LCG(KC_LEFT));
            }
            /* On Linux, send CTRL + ALT + LEFT. */
            else if (detected_host_os() == OS_LINUX) {
                tap_code16(LCA(KC_LEFT));
            }
            /* On MacOs, send Control + LEFT. */
            else {
                tap_code16(LCTL(KC_LEFT));
            }
            break;
        case 5: /* North-West, Undo. */
            tap_code16(C(KC_Z));
            break;
        case 6: /* North, Play/Pause Audio. */
            // tap_code16(KC_MEDIA_PLAY_PAUSE);
            // Open view finder
            if (detected_host_os() == OS_WINDOWS || detected_host_os() == OS_LINUX) {
                tap_code16(G(KC_TAB));
            } else {
                tap_code(KC_MISSION_CONTROL);
            }
            break;
        case 7: /* North-East, Redo. */
            /* On Windows/Linux, send CTRL + Y. */
            if (detected_host_os() == OS_WINDOWS || detected_host_os() == OS_LINUX) {
                tap_code16(C(KC_Y));
            }
            /* On MacOs, send CMD + SHIFT + Z. */
            else {
                tap_code16(G(S(KC_Z)));
            }
            break;
        default:
            break;
    }
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case PKC_TD_DRAG_SCRL:
            if (record->event.pressed) {
                drag_scroll_timer = timer_read();
                update_drag_scroll_state(true); // Always enable immediately on press
            } else {
                if (timer_elapsed(drag_scroll_timer) >= TAPPING_TERM) {
                    // Momentary hold finished: turn off and clear any latch
                    drag_scroll_latched = false;
                    update_drag_scroll_state(false);
                } else {
                    // Quick tap: flip the latched state
                    drag_scroll_latched = !drag_scroll_latched;
                    update_drag_scroll_state(drag_scroll_latched);
                }
            }
            return false;

        case PKC_GESTURE:
            if (record->event.pressed) {
                /* Send correct gesture mode activation based on preference. */
                pointing_device_gestures_start();
            }
            /* Switch is released. */
            else {
                pointing_device_gestures_end();
            }
            return true;
    }
    return true;
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(TD(TD_BACK_FWD), TD(TD_TAB_CLOSE), PKC_TD_DRAG_SCRL, MS_BTN2, MS_BTN1, MS_BTN3),
    // [0] = LAYOUT(MO(1), LCTL(KC_W), MS_BTN4, MOMENTARY_DRAG_SCROLL, MS_BTN1, MS_BTN2),
    //[1] = LAYOUT(KC_TRNS, TD(WIN_TAB), DPI_CONFIG, MS_BTN3, LGUI(KC_LEFT), LGUI(KC_RGHT)),
};
