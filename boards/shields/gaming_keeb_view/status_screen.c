/* Connects ZMK to the drawing code. */
#include "view.h"

#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/display/status_screen.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/matrix.h>
#include <zmk/usb.h>

#define RESET_MS ((int64_t)CONFIG_GAMING_KEEB_VIEW_SESSION_RESET_MIN * 60 * 1000)
#define STATS_PERIOD K_SECONDS(5)

static uint8_t upright_buf[VIEW_BUF_SIZE(VIEW_W, VIEW_H)] __aligned(4);
static uint8_t screen_buf[VIEW_BUF_SIZE(VIEW_H, VIEW_W)] __aligned(4);
static lv_obj_t *upright; /* hidden, drawn upright */
static lv_obj_t *shown;   /* the same picture, rotated */

static struct view_stats stats;
static struct k_spinlock stats_lock;

static void collect(struct view_state *s) {
    /* Also clears padding, so states can be compared with memcmp. */
    memset(s, 0, sizeof(*s));

    s->battery = zmk_battery_state_of_charge();
    s->charging = zmk_usb_is_powered();

    if (zmk_endpoint_get_selected().transport == ZMK_TRANSPORT_USB) {
        s->link = LINK_USB;
    } else {
        s->profile = zmk_ble_active_profile_index() + 1;
        s->link = zmk_ble_active_profile_is_open()        ? LINK_BT_UNPAIRED
                  : zmk_ble_active_profile_is_connected() ? LINK_BT_CONNECTED
                                                          : LINK_BT_SEARCHING;
    }

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    zmk_keymap_layer_id_t id = zmk_keymap_layer_index_to_id(index);
    zmk_keymap_layer_id_t base = zmk_keymap_layer_default();
    const char *name = zmk_keymap_layer_name(id);

    if (name && name[0]) {
        snprintf(s->layer, sizeof(s->layer), "%s", name);
    } else {
        snprintf(s->layer, sizeof(s->layer), "Layer %u", index);
    }
    if (id != base) {
        s->show_hints = true;
        view_hints(s, id, base, ZMK_KEYMAP_LEN);
    }

    k_spinlock_key_t key = k_spin_lock(&stats_lock);
    stats_read(&stats, k_uptime_get(), RESET_MS, &s->minutes, &s->apm);
    k_spin_unlock(&stats_lock, key);
}

/* Runs on the display thread only. */
static void refresh(struct k_work *work) {
    static struct view_state drawn, now;

    if (!shown) {
        return;
    }
    collect(&now);
    if (memcmp(&drawn, &now, sizeof(now)) == 0) {
        return;
    }
    memcpy(&drawn, &now, sizeof(now));

    view_draw(upright, &now);
    lv_draw_sw_rotate(lv_canvas_get_draw_buf(upright)->data, lv_canvas_get_draw_buf(shown)->data,
                      VIEW_W, VIEW_H, lv_draw_buf_width_to_stride(VIEW_W, VIEW_FORMAT),
                      lv_draw_buf_width_to_stride(VIEW_H, VIEW_FORMAT),
                      IS_ENABLED(CONFIG_GAMING_KEEB_VIEW_FLIP) ? LV_DISPLAY_ROTATION_90
                                                               : LV_DISPLAY_ROTATION_270,
                      VIEW_FORMAT);
    lv_obj_invalidate(shown);
}

static K_WORK_DEFINE(refresh_work, refresh);

static void stats_tick(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(stats_work, stats_tick);

static void stats_tick(struct k_work *work) {
    refresh(NULL);
    k_work_schedule_for_queue(zmk_display_work_q(), &stats_work, STATS_PERIOD);
}

static int view_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(eh);

    if (pos) { /* key presses only count; the screen follows every 5 seconds */
        if (pos->state) {
            k_spinlock_key_t key = k_spin_lock(&stats_lock);
            stats_press(&stats, k_uptime_get(), RESET_MS);
            k_spin_unlock(&stats_lock, key);
        }
    } else if (zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &refresh_work);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(gaming_keeb_view, view_listener);
ZMK_SUBSCRIPTION(gaming_keeb_view, zmk_position_state_changed);
ZMK_SUBSCRIPTION(gaming_keeb_view, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(gaming_keeb_view, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(gaming_keeb_view, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(gaming_keeb_view, zmk_usb_conn_state_changed);
ZMK_SUBSCRIPTION(gaming_keeb_view, zmk_ble_active_profile_changed);

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    upright = lv_canvas_create(screen);
    lv_canvas_set_buffer(upright, upright_buf, VIEW_W, VIEW_H, VIEW_FORMAT);
    lv_obj_add_flag(upright, LV_OBJ_FLAG_HIDDEN);

    shown = lv_canvas_create(screen);
    lv_canvas_set_buffer(shown, screen_buf, VIEW_H, VIEW_W, VIEW_FORMAT);
    lv_obj_align(shown, LV_ALIGN_TOP_LEFT, 0, 0);

    stats_tick(NULL);
    return screen;
}
