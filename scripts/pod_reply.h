/* Text replies without an audio cursor. The producer owns its JSON and may
 * release it immediately. Only the LVGL thread measures text or turns pages. */
static char pod_wait_marker, pod_end_marker;
static _Atomic(char *) pod_pending;
static char *pod_text;
static const char *pod_first, *pod_next;
MUSE_CAPTION_BSS static char pod_page[1024];
static int pod_layout = -1;
static uint32_t pod_since, pod_duration;
static bool pod_waiting;
static atomic_bool pod_reading_held;
static uint32_t pod_hold_start;
static bool pod_reply_touching(void);

/* Only the LVGL thread reads touch state and adjusts the page clock.
 * The native Muse task needs just the pause flag for its playback cursor. */
bool pod_reply_held(void)
{
    return atomic_load(&pod_reading_held);
}

static void pod_reply_hold(bool hold)
{
    if (hold) muse_state_poke();
    if (hold == pod_reply_held()) return;
    if (hold) {
        pod_hold_start = lv_tick_get();
    } else if (pod_duration) {
        pod_since += lv_tick_elaps(pod_hold_start);
    }
    atomic_store(&pod_reading_held, hold);
#ifdef ESP_PLATFORM
    ESP_LOGI(TAG, "POD reply %s", hold ? "paused" : "resumed");
#endif
}

static void pod_release(char *p)
{
    if (p != &pod_wait_marker && p != &pod_end_marker) free(p);
}

/* Empty string starts the waiting animation, NULL ends it without a page
 * (e.g. the reply is a generated image). */
void pod_reply_show(const char *text)
{
    char *message = !text ? &pod_end_marker : !*text ? &pod_wait_marker : strdup(text);
    pod_release(atomic_exchange(&pod_pending, message ? message : &pod_end_marker));
    if (!message) muse_state_set_caption("Memoria insufficiente");
    if (text && *text && muse_state_asleep()) muse_state_set_asleep(false);
    muse_state_poke();
}

bool pod_reply_active(void)
{
    return pod_text != NULL;
}

static void pod_reply_tick(void)
{
    char *message = atomic_exchange(&pod_pending, NULL);
    muse_mode_t mode = muse_state_mode(NULL);
    pod_reply_hold(!message && !pod_waiting && s_answer >= 0 &&
                   (mode == MUSE_MODE_SPEAKING || mode == MUSE_MODE_THINKING) &&
                   s_reply_lbl && !lv_obj_has_flag(s_reply_lbl, LV_OBJ_FLAG_HIDDEN) &&
                   !muse_voice_in_call() && pod_reply_touching());
    if (!message && !pod_waiting && !pod_text) return;
    bool owns = (pod_waiting && mode == MUSE_MODE_THINKING) ||
                (pod_text && mode == MUSE_MODE_SPEAKING);
    if (message || !owns) {
        free(pod_text);
        pod_first = pod_next = pod_text = NULL;
        pod_layout = -1;
        pod_duration = 0;
        pod_waiting = false;
        if (!message || (!owns && mode != MUSE_MODE_IDLE)) {
            pod_release(message);
            return;
        }
        if (message == &pod_end_marker) {
            if (owns) muse_state_set_mode(MUSE_MODE_IDLE);
            return;
        }
        pod_waiting = message == &pod_wait_marker;
        if (!pod_waiting) {
            pod_first = pod_text = message;
            muse_state_set_caption("%s", "");
        }
        muse_state_set_mode(pod_waiting ? MUSE_MODE_THINKING : MUSE_MODE_SPEAKING);
        return;
    }
    if (!pod_text || !pod_duration || pod_reply_held() || lv_tick_elaps(pod_since) < pod_duration) return;
    if (*pod_next) {
        pod_first = pod_next;
        pod_layout = -1;
        pod_duration = 0;
        return;
    }
    free(pod_text);
    pod_first = pod_next = pod_text = NULL;
    muse_state_set_mode(MUSE_MODE_IDLE);
    muse_state_poke();
#ifdef ESP_PLATFORM
    ESP_LOGI(TAG, "POD reply finished");
#endif
}

/* Keep the byte offsets in the original UTF-8 string so the voice playback
 * cursor and the reading timer use identical page boundaries. */
static int pod_wrap_page(const answer_layout_t *box, const char *text, const char *first,
                         char *out, size_t cap, const char **next, bool markdown)
{
    const char *p = first, *last = p;
    size_t used = 0;
    int rows = 0;
    uint64_t wrapped = 0;
    while (rows < box->lines) {
        const char *start, *q = p;
        size_t len;
        /* Let the font decide how many characters fit, including narrow ones. */
        if (!next_line(&q, box->w, box->row_width[rows], &start, &len)) break;
        if (used + (rows != 0) + len >= cap) break;
        last = start;
        if (!starts_line(text, start)) wrapped |= 1ULL << rows;
        if (rows++) out[used++] = '\n';
        memcpy(out + used, start, len);
        used += len;
        p = q;
    }
    out[used] = 0;
    if (markdown) muse_text_strip_markdown(out, wrapped);
    p += strspn(p, " \n");
    /* Leave one line of context on the next page, like Muse voice captions. */
    *next = *p && rows > 1 ? last : p;
    return rows;
}

bool pod_caption_at(const char *text, size_t at, char *out, size_t cap, bool markdown)
{
    const answer_layout_t *box = &s_answers[s_page_for >= 0 ? s_page_for : ANSWER_HEARD];
    if (!cap || !box->lines) return false;
    const char *first = text, *next;
    for (;;) {
        if (!pod_wrap_page(box, text, first, out, cap, &next, markdown)) return false;
        if (!*next || (size_t)(next - text) > at) return true;
        first = next;
    }
}

static bool pod_reply_page(int layout, bool resized)
{
    if (!resized && pod_layout == layout) return false;
    pod_layout = layout;
    const answer_layout_t *box = &s_answers[layout];
    int rows = pod_wrap_page(box, pod_text, pod_first, pod_page, sizeof pod_page, &pod_next, true);
    if (!rows) pod_next = "";
    muse_text_to_caption(pod_page, sizeof pod_page);
    pod_since = lv_tick_get();
    if (pod_reply_held()) pod_hold_start = pod_since;
    pod_duration = 3500 + 1000 * rows;
#ifdef ESP_PLATFORM
    ESP_LOGI(TAG, "POD reply rows=%d avatar=%d width=%d bottom=%d size=%d capacity=%d",
             rows, box->px, box->row_width[0], box->row_width[box->lines - 1], s_read_size, box->lines);
#endif
    muse_state_poke();
    return true;
}
