/*
 * Key hints for the active layer, read from the live keymap so they stay right
 * after changes in ZMK Studio. F-keys are left out: they are easy to remember
 * and would fill the whole screen.
 */
#include "view.h"

#include <stdio.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zmk/behavior.h>
#include <zmk/keymap.h>

/* Last: keys.h defines very short names (A, R, UP) that upset other headers. */
#include <dt-bindings/zmk/bt.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/keys.h>

#ifndef BEHAVIOR_NAME
#define BEHAVIOR_NAME(label)                                                                       \
    COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(label)), (DEVICE_DT_NAME(DT_NODELABEL(label))), (""))
#endif

#define IS(b, label) (strcmp((b)->behavior_dev, BEHAVIOR_NAME(label)) == 0)

static const struct {
    uint32_t usage;
    const char *name;
} names[] = {
    {ESC, "Esc"},          {TAB, "Tab"},           {SPACE, "Spc"},       {RET, "Ent"},
    {BSPC, "Bsp"},         {DEL, "Del"},           {FSLH, "/"},          {BSLH, "\\"},
    {COMMA, ","},          {DOT, "."},             {SEMI, ";"},          {SQT, "'"},
    {MINUS, "-"},          {EQUAL, "="},           {GRAVE, "`"},         {LBKT, "["},
    {RBKT, "]"},           {LEFT, "Left"},         {RIGHT, "Right"},     {UP, "Up"},
    {DOWN, "Down"},        {HOME, "Home"},         {END, "End"},         {PG_UP, "PgUp"},
    {PG_DN, "PgDn"},       {CAPS, "Caps"},         {PSCRN, "Print"},     {INS, "Ins"},
    {LSHFT, "Sft"},        {RSHFT, "Sft"},         {LCTRL, "Ctl"},       {RCTRL, "Ctl"},
    {LALT, "Alt"},         {RALT, "Alt"},          {LGUI, "Win"},        {RGUI, "Win"},
    {C_VOL_UP, "Vol +"},   {C_VOL_DN, "Vol -"},    {C_MUTE, "Mute"},     {C_PP, "Play"},
    {C_NEXT, "Next"},      {C_PREV, "Prev"},       {C_STOP, "Stop"},     {C_BRI_UP, "Light +"},
    {C_BRI_DN, "Light -"},
};

static bool key_name(uint32_t usage, char *out, size_t len) {
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (names[i].usage == usage) {
            snprintf(out, len, "%s", names[i].name);
            return true;
        }
    }
    if (usage >= A && usage <= Z) {
        snprintf(out, len, "%c", (char)('A' + (usage - A)));
        return true;
    }
    if (usage >= N1 && usage <= N0) {
        snprintf(out, len, "%c", "1234567890"[usage - N1]);
        return true;
    }
    return false;
}

static bool is_bt_select(const struct zmk_behavior_binding *b) {
    return b && b->behavior_dev && IS(b, bt) && b->param1 == BT_SEL_CMD;
}

static bool action_name(const struct zmk_behavior_binding *b, char *out, size_t len) {
    if (IS(b, kp)) {
        return key_name(b->param1, out, len);
    }
    if (IS(b, mo) || IS(b, tog)) {
        const char *name = zmk_keymap_layer_name(b->param1);
        if (name && name[0]) {
            snprintf(out, len, "%s", name);
        } else {
            snprintf(out, len, "Layer %u", (unsigned int)(b->param1 & 0xff));
        }
        return true;
    }
    if (IS(b, bt)) {
        switch (b->param1) {
        case BT_SEL_CMD:
            snprintf(out, len, "BT");
            return true;
        case BT_CLR_CMD:
            snprintf(out, len, "Forget");
            return true;
        case BT_CLR_ALL_CMD:
            snprintf(out, len, "Clear all");
            return true;
        case BT_NXT_CMD:
            snprintf(out, len, "BT next");
            return true;
        case BT_PRV_CMD:
            snprintf(out, len, "BT prev");
            return true;
        default:
            return false;
        }
    }
    const char *fixed = IS(b, out)             ? "USB/BT"
                        : IS(b, bootloader)    ? "Flash"
                        : IS(b, sys_reset)     ? "Reset"
                        : IS(b, studio_unlock) ? "Studio"
                                               : NULL;
    if (!fixed) {
        return false;
    }
    snprintf(out, len, "%s", fixed);
    return true;
}

/* What is printed on the key: its name on the base layer. */
static bool keycap(uint8_t base_id, uint16_t pos, char *out, size_t len) {
    const struct zmk_behavior_binding *b = zmk_keymap_get_layer_binding_at_idx(base_id, pos);
    return b && b->behavior_dev && IS(b, kp) && key_name(b->param1, out, len);
}

void view_hints(struct view_state *s, uint8_t layer_id, uint8_t base_id, uint16_t positions) {
    s->hint_count = 0;
    for (uint16_t pos = 0; pos < positions && s->hint_count < MAX_HINTS; pos++) {
        const struct zmk_behavior_binding *b = zmk_keymap_get_layer_binding_at_idx(layer_id, pos);
        struct view_hint h = {0};

        if (!b || !b->behavior_dev || !keycap(base_id, pos, h.key, sizeof(h.key)) ||
            !action_name(b, h.label, sizeof(h.label))) {
            continue;
        }
        if (is_bt_select(b)) { /* 1 2 3 4 5 -> "1-5" */
            uint16_t last = pos;
            while (last + 1 < positions &&
                   is_bt_select(zmk_keymap_get_layer_binding_at_idx(layer_id, last + 1))) {
                last++;
            }
            char to[sizeof(h.key)];
            if (last > pos && strlen(h.key) == 1 && keycap(base_id, last, to, sizeof(to)) &&
                strlen(to) == 1) {
                h.key[1] = '-';
                h.key[2] = to[0];
                h.key[3] = '\0';
                pos = last;
            }
        }
        s->hints[s->hint_count++] = h;
    }
}
