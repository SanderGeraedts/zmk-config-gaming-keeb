#include "view.h"

#include <string.h>

#define SLOTS 12
#define SLOT_MS 5000

static void advance(struct view_stats *s, int64_t now, int64_t reset_ms) {
    if (s->started && now - s->last_press >= reset_ms) {
        memset(s, 0, sizeof(*s));
    }
    int64_t slot = now / SLOT_MS;
    int64_t steps = slot - s->slot;
    for (int64_t i = 1; i <= steps && i <= SLOTS; i++) {
        s->presses[(s->slot + i) % SLOTS] = 0;
    }
    s->slot = slot;
}

void stats_press(struct view_stats *s, int64_t now, int64_t reset_ms) {
    advance(s, now, reset_ms);
    if (!s->started) {
        s->started = true;
        s->session_start = now;
    }
    s->last_press = now;
    s->presses[s->slot % SLOTS]++;
}

void stats_read(struct view_stats *s, int64_t now, int64_t reset_ms, uint32_t *minutes,
                uint16_t *apm) {
    advance(s, now, reset_ms);
    *minutes = 0;
    *apm = 0;
    if (!s->started) {
        return;
    }
    int64_t played = now - s->session_start;
    *minutes = played / 60000;

    uint32_t sum = 0;
    for (int i = 0; i < SLOTS; i++) {
        sum += s->presses[i];
    }
    /* The slots cover the current, unfinished one plus 11 full ones. */
    int64_t window = (SLOTS - 1) * SLOT_MS + now % SLOT_MS;
    if (played < window) {
        window = played;
    }
    if (window < 10000) {
        window = 10000; /* no silly numbers in the first seconds */
    }
    *apm = (uint16_t)((sum * 60000 + window / 2) / window);
}
