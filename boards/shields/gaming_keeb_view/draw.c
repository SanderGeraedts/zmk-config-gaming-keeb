/* Pure drawing: no ZMK in here, so it can also be rendered on a PC. */
#include "view.h"

#include <stdio.h>

#define BLACK lv_color_black()
#define WHITE lv_color_white()

static void rect(lv_obj_t *c, int x, int y, int w, int h, lv_color_t color) {
    lv_layer_t layer;
    lv_draw_rect_dsc_t d;
    lv_area_t a = {x, y, x + w - 1, y + h - 1};

    lv_draw_rect_dsc_init(&d);
    d.bg_color = color;
    lv_canvas_init_layer(c, &layer);
    lv_draw_rect(&layer, &d, &a);
    lv_canvas_finish_layer(c, &layer);
}

static void text(lv_obj_t *c, int x, int y, int w, const lv_font_t *font, lv_text_align_t align,
                 lv_color_t color, const char *txt) {
    lv_layer_t layer;
    lv_draw_label_dsc_t d;
    lv_area_t a = {x, y, x + w - 1, y + font->line_height - 1};

    lv_draw_label_dsc_init(&d);
    d.font = font;
    d.align = align;
    d.color = color;
    d.text = txt;
    d.flag = LV_TEXT_FLAG_EXPAND; /* never wrap, just clip */
    lv_canvas_init_layer(c, &layer);
    lv_draw_label(&layer, &d, &a);
    lv_canvas_finish_layer(c, &layer);
}

static int text_width(const lv_font_t *font, const char *txt) {
    lv_point_t size;
    lv_text_get_size(&size, txt, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_EXPAND);
    return size.x;
}

static void draw_top(lv_obj_t *c, const struct view_state *s) {
    char buf[16];
    int level = s->battery > 100 ? 100 : s->battery;

    rect(c, 0, 3, 24, 11, BLACK);
    rect(c, 1, 4, 22, 9, WHITE);
    rect(c, 24, 6, 2, 5, BLACK);
    if (level > 0) {
        rect(c, 2, 5, (level * 20 + 99) / 100, 7, BLACK);
    }
    if (s->charging) {
        text(c, 28, 1, 12, &lv_font_montserrat_12, LV_TEXT_ALIGN_LEFT, BLACK, LV_SYMBOL_CHARGE);
    }

    switch (s->link) {
    case LINK_USB:
        snprintf(buf, sizeof(buf), LV_SYMBOL_USB);
        break;
    case LINK_BT_CONNECTED:
        snprintf(buf, sizeof(buf), LV_SYMBOL_BLUETOOTH "%u", s->profile);
        break;
    case LINK_BT_SEARCHING:
        snprintf(buf, sizeof(buf), LV_SYMBOL_BLUETOOTH "%u" LV_SYMBOL_CLOSE, s->profile);
        break;
    default:
        snprintf(buf, sizeof(buf), LV_SYMBOL_BLUETOOTH "%u?", s->profile);
        break;
    }
    text(c, 34, 1, 34, &lv_font_montserrat_14, LV_TEXT_ALIGN_RIGHT, BLACK, buf);
    rect(c, 0, 19, VIEW_W, 1, BLACK);
}

static void draw_layer(lv_obj_t *c, const struct view_state *s) {
    static const lv_font_t *const fonts[] = {&lv_font_montserrat_24, &lv_font_montserrat_18,
                                             &lv_font_montserrat_14, &lv_font_montserrat_12};
    const lv_font_t *font = fonts[0];

    for (int i = 0; i < 4; i++) {
        font = fonts[i];
        if (text_width(font, s->layer) <= VIEW_W - 2) {
            break;
        }
    }
    /* Too long even in the smallest font: show the start of the name. */
    lv_text_align_t align =
        text_width(font, s->layer) > VIEW_W ? LV_TEXT_ALIGN_LEFT : LV_TEXT_ALIGN_CENTER;
    text(c, 0, 67 - font->line_height / 2, VIEW_W, font, align, BLACK, s->layer);
}

static void draw_hints(lv_obj_t *c, const struct view_state *s) {
    const lv_font_t *font = &lv_font_montserrat_12;
    int key_w = 0;

    rect(c, 0, 23, VIEW_W, 17, BLACK);
    text(c, 0, 24, VIEW_W, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER, WHITE, s->layer);

    for (int i = 0; i < s->hint_count; i++) {
        key_w = LV_MAX(key_w, text_width(font, s->hints[i].key));
    }
    for (int i = 0; i < s->hint_count; i++) {
        int y = 42 + i * 14;
        text(c, 0, y, key_w, font, LV_TEXT_ALIGN_LEFT, BLACK, s->hints[i].key);
        text(c, key_w + 3, y, VIEW_W - key_w - 3, font, LV_TEXT_ALIGN_LEFT, BLACK,
             s->hints[i].label);
    }
}

static void draw_bottom(lv_obj_t *c, const struct view_state *s) {
    char buf[16];
    unsigned int m = s->minutes > 5999 ? 5999 : s->minutes;

    rect(c, 0, 115, VIEW_W, 1, BLACK);
    snprintf(buf, sizeof(buf), "%u:%02u", m / 60, m % 60);
    text(c, 0, 118, VIEW_W, &lv_font_montserrat_18, LV_TEXT_ALIGN_CENTER, BLACK, buf);
    snprintf(buf, sizeof(buf), "%u APM", s->apm > 999 ? 999 : s->apm);
    text(c, 0, 141, VIEW_W, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER, BLACK, buf);
}

void view_draw(lv_obj_t *canvas, const struct view_state *s) {
    lv_canvas_fill_bg(canvas, WHITE, LV_OPA_COVER);
    draw_top(canvas, s);
    if (s->show_hints && s->hint_count > 0) {
        draw_hints(canvas, s);
    } else {
        draw_layer(canvas, s);
    }
    draw_bottom(canvas, s);
}
