/* Render the paired portrait or video directly into LVGL's clipped RGB565
 * strips. No full-size intermediate framebuffer on the S3. */
#pragma once
#include <stdatomic.h>
#include <math.h>
#include <string.h>

atomic_bool pod_avatar_scrolling;

#ifndef POD_AVATAR_TEST
static void pod_avatar_scroll(lv_event_t *event)
{
    if (lv_event_get_target(event) != s_tv) return;
    bool moving = lv_event_get_code(event) == LV_EVENT_SCROLL_BEGIN;
    /* A drag has no animation. Only shorten the snap after release. */
    static int64_t snap_start;
    if (moving) {
        lv_anim_t *snap = lv_event_get_param(event);
        snap_start = snap ? esp_timer_get_time() : 0;
        if (snap) lv_anim_set_duration(snap, 145);
    } else if (snap_start) {
        /* LVGL 9.6 ends the input gesture (param = indev) immediately after
         * starting its snap. The animation sends its own end with NULL. */
        if (lv_event_get_param(event)) return;
        ESP_LOGI(TAG, "POD swipe snap %d ms", (int)((esp_timer_get_time() - snap_start) / 1000));
        snap_start = 0;
    }
    atomic_store(&pod_avatar_scrolling, moving);
    if (!moving && s_canvas) lv_obj_invalidate(s_canvas);
}
#endif

static inline uint16_t pod_average565(uint16_t a, uint16_t b)
{
    return (uint16_t)((a & b) + (((a ^ b) & 0xf7deu) >> 1));
}

/* For the usual 192 -> 320 video, each three samples produce five.
 * The SDK's fast interpolation rounds the quarter-pixel phases to the
 * nearest half. Do the same in groups, including partially visible strips. */
static void pod_video_row(const uint16_t *pixels, int y, int first, int last, uint16_t *dst)
{
    const int phase = y % 5;
    const uint16_t *a = pixels + (3 * (y / 5) + phase / 2) * 192;
    const uint16_t *b = (phase & 1) ? a + 192 : a;
    for (int x = first - first % 5; x <= last; x += 5) {
        int i = x / 5 * 3;
        uint16_t l = a[i], m = a[i+1], r = a[i+2];
        if (b != a) {
            l = pod_average565(l, b[i]);
            m = pod_average565(m, b[i+1]);
            r = pod_average565(r, b[i+2]);
        }
        if (x >= first) *dst++ = l;
        if (x+1 >= first && x+1 <= last) *dst++ = pod_average565(l, m);
        if (x+2 >= first && x+2 <= last) *dst++ = m;
        if (x+3 >= first && x+3 <= last) *dst++ = pod_average565(m, r);
        if (x+4 <= last) *dst++ = r;
    }
}

/* Fade the outer 9% to the black of the OLED. The radius is expressed in
 * half pixels, so even and odd canvas sizes share the exact same centre. */
static inline uint16_t pod_avatar_dim(uint16_t pixel, unsigned weight)
{
    return (uint16_t)((((pixel & 0xf81fu) * weight >> 5) & 0xf81fu) |
                      (((pixel & 0x07e0u) * weight >> 5) & 0x07e0u));
}

static bool pod_avatar_blit(const muse_avatar_pixels_t *image, int edge,
                            const muse_avatar_transform_t *t, uint16_t background,
                            uint16_t *dst, int stride, int x0, int x1, int y0, int y1)
{
    if (!image || !image->pixels || !dst || !t || edge < 1 || edge > 512 ||
        x0 < 0 || y0 < 0 || x1 >= edge || y1 >= edge || x0 > x1 || y0 > y1 ||
        stride < x1 - x0 + 1 || image->width < 1 || image->height < 1 ||
        image->width > MUSE_AVATAR_MAX_EDGE || image->height > MUSE_AVATAR_MAX_EDGE)
        return false;
    bool fast = atomic_load(&pod_avatar_scrolling) && image->width == image->height;
    bool video = !fast && edge == 320 && image->width == 192 && image->height == 192 &&
                 t->filter == MUSE_AVATAR_FAST_SMOOTH && t->zoom_x == 1000 &&
                 t->zoom_y == 1000 && !t->offset_y;
    if (!fast && !video && !muse_avatar_blit_transform(image, edge, t, background, dst, stride,
                                             x0, x1, y0, y1)) return false;
    int step = (image->width << 16) / edge;
    int outer = edge * edge;
    int inner = outer * 83 / 100;
    int scale = (32 << 16) / (outer - inner);
    for (int y = y0; y <= y1; ++y) {
        uint16_t *row = dst + (y - y0) * stride;
        int dy = 2 * y + 1 - edge;
        int limit = outer - dy * dy;
        int span = (int)sqrtf((float)limit);
        int left = (edge - span) / 2, right = edge - 1 - left;
        if (right < x0 || left > x1) {
            memset(row, 0, (x1 - x0 + 1) * sizeof(*row));
            continue;
        }
        if (left > x0) memset(row, 0, (left - x0) * sizeof(*row));
        if (right < x1) memset(row + right + 1 - x0, 0, (x1 - right) * sizeof(*row));
        int first = left > x0 ? left : x0, last = right < x1 ? right : x1;
        /* While dragging, skip interpolation and read just one sample per
         * visible pixel. The final scroll event requests a smooth redraw. */
        if (fast) {
            int sy = (y * step + step / 2) >> 16;
            const uint16_t *src = image->pixels + sy * image->width;
            int u = first * step + step / 2;
            for (int x = first; x <= last; ++x, u += step) row[x - x0] = src[u >> 16];
        } else if (video) {
            pod_video_row(image->pixels, y, first, last, row + first - x0);
        }
        int core = inner > dy * dy ? (int)sqrtf((float)(inner - dy * dy)) : 0;
        int lo = (edge - core) / 2, hi = edge - lo;
        for (int x = first; x <= last;) {
            if (x >= lo && x < hi && core) { x = hi; continue; }
            int dx = 2 * x + 1 - edge;
            int weight = ((limit - dx * dx) * scale) >> 16;
            if (weight < 32) row[x - x0] = pod_avatar_dim(row[x - x0], weight > 0 ? weight : 0);
            ++x;
        }
    }
    return true;
}
