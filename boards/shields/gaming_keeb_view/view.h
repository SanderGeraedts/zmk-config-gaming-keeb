#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

/* The nice!view is 160x68; we draw upright (68 wide, 160 high) and rotate. */
#define VIEW_W 68
#define VIEW_H 160
#define VIEW_FORMAT LV_COLOR_FORMAT_L8
#define VIEW_BUF_SIZE(w, h)                                                                        \
    LV_CANVAS_BUF_SIZE(w, h, LV_COLOR_FORMAT_GET_BPP(VIEW_FORMAT), LV_DRAW_BUF_STRIDE_ALIGN)

#define MAX_HINTS 5

enum view_link { LINK_USB, LINK_BT_CONNECTED, LINK_BT_SEARCHING, LINK_BT_UNPAIRED };

struct view_hint {
    char key[6];
    char label[12];
};

struct view_state {
    uint8_t battery;
    bool charging;
    enum view_link link;
    uint8_t profile; /* 1-5 */
    bool show_hints;
    char layer[20];
    uint8_t hint_count;
    struct view_hint hints[MAX_HINTS];
    uint32_t minutes;
    uint16_t apm;
};

/* draw.c */
void view_draw(lv_obj_t *canvas, const struct view_state *s);

/* hints.c: fill s->hints from the keymap as it is right now */
void view_hints(struct view_state *s, uint8_t layer_id, uint8_t base_id, uint16_t positions);

/* stats.c, all times in ms since boot */
struct view_stats {
    bool started;
    int64_t session_start;
    int64_t last_press;
    int64_t slot;
    uint16_t presses[12]; /* 5 s each: one minute */
};
void stats_press(struct view_stats *s, int64_t now, int64_t reset_ms);
void stats_read(struct view_stats *s, int64_t now, int64_t reset_ms, uint32_t *minutes,
                uint16_t *apm);
