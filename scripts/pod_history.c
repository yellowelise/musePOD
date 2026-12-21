/* Merge the local OpenRouter archive with public Muse messages. Keep one
 * Muse entry in hand so a local turn never consumes the remote cursor. */
#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "muse_latest_reply.h"
#include "muse_text.h"
#ifdef POD_SIMULATOR
#define EXT_RAM_BSS_ATTR
#define POD_MESSAGES_ONLY
#include "pod_history_page.h"
static void build_chat_tabs(void);
static void stop_request(void);
#else
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"
#include "muse_link.h"
#include "pod_history_page.h"
#endif

#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "pod_endpoint.h"
#endif
#ifdef POD_DIRECT
#define HISTORY_LIMIT (20 + POD_SAVED_ROWS)
extern bool pod_saved_start(void);
extern int pod_saved_poll(pod_message_t **out);
extern bool pod_reopen(uint32_t id);
static bool loading_local,waiting_local;
#else
#define HISTORY_LIMIT 20
#endif
#define TIMEOUT_MS 12000

static lv_obj_t *tile, *heading, *scroll, *body, *older, *newer, *refresh;
static muse_latest_reply_font_t font_for;
#ifdef POD_DIRECT
/* Only the visible history page needs a merged copy of the two archives. */
static pod_message_t *messages;
#else
static EXT_RAM_BSS_ATTR pod_message_t messages[HISTORY_LIMIT];
#endif
static int count, index_now, skipped;
static bool visible, more, showing_notice;
static int64_t cursor, request;
static atomic_bool forgotten;
#ifdef ESP_PLATFORM
extern bool pod_cloud_check(void);
extern unsigned pod_cloud_screen(char *out, size_t cap);
static bool checking;
static unsigned previous_screen;
static char screen_info[140];
static uint32_t opened;
#endif

#ifndef POD_SIMULATOR
static uint32_t started;
static EXT_RAM_BSS_ATTR pod_message_t incoming;
static pod_message_t *local;
static int local_count,local_at;
static bool initialized,has_incoming,remote_more;
/* A cancelled request can still call back. The generation protects a later
 * visit. Once complete, the buffer belongs exclusively to the UI task. */
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static uintptr_t generation;
static EXT_RAM_BSS_ATTR char response[16385];
static size_t used;
static int status;
static atomic_bool complete;

void pod_history_forget(void);
void pod_history_forget(void)
{
    atomic_store(&forgotten, true);
}

static void receive(void *context, int code, const uint8_t *data, size_t n, bool end)
{
    portENTER_CRITICAL(&guard);
    if ((uintptr_t)context == generation && !atomic_load(&complete)) {
        if (code) status = code;
        if (n > sizeof(response) - 1 - used) status = MUSE_LINK_REQ_TOO_LARGE;
        if (status == 200 && n) {
            memcpy(response + used, data, n);
            used += n;
        }
        if (end || status < 0) {
            response[used] = 0;
            atomic_store(&complete, true);
        }
    }
    portEXIT_CRITICAL(&guard);
}

static void stop_request(void)
{
    portENTER_CRITICAL(&guard);
    ++generation;
    portEXIT_CRITICAL(&guard);
    if (request) muse_link_req_cancel(request);
    request = 0;
    atomic_store(&complete, false);
    memset(response, 0, used);
    used = 0;
    status = 0;
}
#endif

static void clear_history(void)
{
#ifdef ESP_PLATFORM
    checking = false;
    memset(screen_info, 0, sizeof(screen_info));
#endif
    stop_request();
#ifndef POD_SIMULATOR
    free(local);
    local=NULL;
    local_at=local_count=0;
    initialized=has_incoming=false;
    remote_more=true;
    memset(&incoming,0,sizeof incoming);
#ifdef POD_DIRECT
    loading_local=waiting_local=false;
#endif
#endif
    lv_label_set_text_static(body, "");
    lv_label_set_text(heading, "");
#ifdef POD_DIRECT
    free(messages);
    messages=NULL;
#else
    memset(messages, 0, sizeof(messages));
#endif
    count = index_now = skipped = 0;
    cursor = 0;
    more = true;
}

static void show(const char *notice)
{
    showing_notice = notice != NULL;
    if (notice) {
        lv_label_set_text(heading, "Cronologia");
    } else {
        const pod_message_t *row = &messages[index_now];
        const char *name=row->provider[0]?row->provider:"Muse";
        lv_label_set_text_fmt(heading, "%s%s  /  %d", row->user ? "Tu - " : "", name, index_now + 1);
        notice = row->text;
    }
    lv_obj_set_style_text_color(body,lv_color_hex(!showing_notice && count && messages[index_now].picture ?
                                  0x78edce : 0xeee9ff),0);
    const unsigned char *p = (const unsigned char *)notice;
    while (*p && *p < 128) ++p;
    lv_obj_set_style_text_font(body, *p ? font_for(notice) : &lv_font_montserrat_20, 0);
    lv_label_set_text_static(body, notice);
    lv_obj_update_layout(scroll);
    lv_obj_scroll_to_y(scroll, 0, LV_ANIM_OFF);
    bool can_go_back = count && (index_now + 1 < count || more);
    lv_obj_set_state(older, LV_STATE_DISABLED, request || !can_go_back);
    lv_obj_set_state(newer, LV_STATE_DISABLED, request || (!index_now && !showing_notice) || !count);
    lv_obj_set_state(refresh, LV_STATE_DISABLED, request != 0);
}

static void prepare_text(pod_message_t *row)
{
    muse_text_strip_markdown(row->text, 0);
    muse_text_to_caption(row->text, sizeof(row->text));
    if (!row->text[0]) strcpy(row->text, "Messaggio senza testo");
}

#ifdef POD_SIMULATOR
static void fetch(void);
#else
static void next_message(const char *error)
{
    bool take_local=local_at<local_count && (!has_incoming || !local[local_at].at ||
                     local[local_at].at>=incoming.at);
    if(take_local || has_incoming){
        if(take_local)messages[count]=local[local_at++];
        else {messages[count]=incoming;has_incoming=false;}
        prepare_text(&messages[count]);
        index_now=count++;
        if(count-local_at>=20)remote_more=false;
        more=local_at<local_count || has_incoming || remote_more;
        show(NULL);
    }else{
        more=false;
        show(error?error:count?NULL:"Nessun messaggio.");
    }
}

static void fetch(void)
{
    if(!initialized){
#ifdef POD_DIRECT
#ifdef ESP_PLATFORM
        messages=heap_caps_calloc(HISTORY_LIMIT,sizeof *messages,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
        messages=calloc(HISTORY_LIMIT,sizeof *messages);
#endif
        if(!messages){
            show("Memoria insufficiente. Riprova con il tasto centrale.");
            return;
        }
#endif
        initialized=true;
#ifdef POD_DIRECT
        started=lv_tick_get();
        waiting_local=!pod_saved_start();
        loading_local=true;
        show("Caricamento...");
        return;
#endif
    }
    if(has_incoming || !remote_more){next_message(NULL);return;}
    char path[80] = "/chat/history?limit=1";
    if (cursor) snprintf(path, sizeof(path), "/chat/history?limit=1&before_seq=%" PRId64, cursor);
    static const char *const headers[] = {"Accept", "application/json", NULL};
    started = lv_tick_get();
    request = muse_link_req_open("GET", path, headers, true, receive, (void *)generation);
    if(request)show("Caricamento...");
    else {
        remote_more=false;
        next_message("Muse non connesso. Riprova con il tasto centrale.");
    }
}
#endif

static void navigate_to(lv_obj_t *target)
{
    if (!visible || request || atomic_load(&forgotten)) return;
#ifdef POD_DIRECT
    if(loading_local)return;
#endif
    if (target == refresh) {
        clear_history();
        fetch();
    } else if (target == older) {
        if (index_now + 1 < count) {
            ++index_now;
            show(NULL);
        } else if (more && count < HISTORY_LIMIT) {
            skipped = 0;
            fetch();
        }
    } else if (count) {
        if (index_now && !showing_notice) --index_now;
        show(NULL);
    }
}

static void navigate(lv_event_t *event)
{
    navigate_to(lv_event_get_target(event));
}

void pod_history_step(int direction)
{
    lv_obj_t *button = direction > 0 ? newer : older;
    if (visible && count && !lv_obj_has_state(button, LV_STATE_DISABLED)) navigate_to(button);
}

static lv_obj_t *control(int x, const char *label)
{
    lv_obj_t *button = lv_button_create(tile);
    lv_obj_set_size(button, x ? 104 : 54, 48);
    lv_obj_align(button, LV_ALIGN_TOP_MID, x, 360);
    lv_obj_set_style_radius(button, 24, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(x ? 0x40335e : 0x8056c7), 0);
    lv_obj_set_style_opa(button, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_t *text = lv_label_create(button);
    lv_obj_set_style_text_font(text, x ? &lv_font_montserrat_16 : &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(text, lv_color_white(), 0);
    lv_label_set_text_static(text, label);
    lv_obj_center(text);
    lv_obj_add_event_cb(button, navigate, LV_EVENT_SHORT_CLICKED, NULL);
    return button;
}

#ifdef ESP_PLATFORM
static void check_code(lv_event_t *event)
{
    (void)event;
    if (!visible) return;
    clear_history();
    opened = lv_tick_get();
    previous_screen = pod_cloud_screen(screen_info, sizeof(screen_info));
    checking = pod_cloud_check();
    show(checking ? "Connessione..." : "POD occupato. Riprova.");
    lv_label_set_text(heading, "Verifica dispositivo");
}
#endif

#ifdef POD_DIRECT
static void open_saved(lv_event_t *event)
{
    (void)event;
    if(!visible || showing_notice || !count || atomic_load(&forgotten))return;
    uint32_t id=messages[index_now].picture;
    if(id && !pod_reopen(id))show("POD occupato. Riprova con Dopo.");
}
#endif

void muse_latest_reply_build(lv_obj_t *tv, muse_latest_reply_font_t font)
{
    font_for = font;
#ifdef POD_SIMULATOR
    tile = lv_tileview_add_tile(tv, 1, 0, LV_DIR_HOR);
#else
    tile = lv_tileview_add_tile(tv, 0, 0, LV_DIR_RIGHT);
#endif
    lv_obj_set_style_bg_color(tile, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
    lv_obj_set_scrollbar_mode(tile, LV_SCROLLBAR_MODE_OFF);
#ifdef POD_SIMULATOR
    build_chat_tabs();
#elif defined(ESP_PLATFORM)
    lv_obj_t *check = lv_button_create(tile);
    lv_obj_set_size(check, 132, 38);
    lv_obj_align(check, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_bg_color(check, lv_color_hex(0x40335e), 0);
    lv_obj_set_style_radius(check, 19, 0);
    lv_obj_set_style_shadow_width(check, 0, 0);
    lv_obj_t *title = lv_label_create(check);
#ifdef POD_DIRECT
    lv_label_set_text_static(title, "AI diretta");
#else
    lv_label_set_text_static(title, "AI  /  2FA");
#endif
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_center(title);
    lv_obj_add_event_cb(check, check_code, LV_EVENT_SHORT_CLICKED, NULL);
#else
    lv_obj_t *title = lv_label_create(tile);
    lv_label_set_text_static(title, "CHAT");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xb69aff), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 32);
#endif
    heading = lv_label_create(tile);
    lv_label_set_text(heading, "");
    lv_obj_set_style_text_font(heading, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(heading, lv_color_white(), 0);
#if defined(POD_SIMULATOR) || defined(ESP_PLATFORM)
    lv_obj_align(heading, LV_ALIGN_TOP_MID, 0, 70);
#else
    lv_obj_align(heading, LV_ALIGN_TOP_MID, 0, 60);
#endif
    scroll = lv_obj_create(tile);
    lv_obj_remove_style_all(scroll);
    lv_obj_set_size(scroll, 344, 244);
#ifdef POD_DIRECT
    lv_obj_add_event_cb(scroll,open_saved,LV_EVENT_SHORT_CLICKED,NULL);
#endif
    lv_obj_align(scroll, LV_ALIGN_TOP_MID, 0, 101);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);
    lv_obj_add_flag(scroll, LV_OBJ_FLAG_SCROLL_CHAIN_HOR);
    lv_obj_set_scrollbar_mode(scroll, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_style_bg_color(scroll, lv_color_hex(0xb69aff), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(scroll, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(scroll, 3, LV_PART_SCROLLBAR);
    body = lv_label_create(scroll);
    lv_label_set_text_static(body, "");
    lv_obj_set_width(body, 328);
    lv_obj_set_x(body, 6);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(body, lv_color_hex(0xeee9ff), 0);
    lv_obj_set_style_text_line_space(body, 6, 0);
    lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_LEFT, 0);
    older = control(-89, LV_SYMBOL_LEFT " Prima");
    refresh = control(0, LV_SYMBOL_REFRESH);
    newer = control(89, "Dopo " LV_SYMBOL_RIGHT);
}

lv_obj_t *muse_latest_reply_tile(void) { return tile; }

void muse_latest_reply_set_visible(bool active)
{
    if (active == visible) return;
    visible = active;
    clear_history();
    if (active) fetch();
}

#ifdef POD_SIMULATOR
#include "sim_history.h"
#else
void muse_latest_reply_tick(void)
{
    if (!tile) return;
    if (atomic_exchange(&forgotten, false)) {
        clear_history();
        if (visible) show("Account cambiato. Riapri la cronologia.");
        return;
    }
#ifdef ESP_PLATFORM
    if (checking && visible) {
        if (lv_tick_elaps(opened) > 25000) {
            clear_history();
            show("Tocca AI per aggiornare o la freccia per la chat.");
        } else {
            char current[sizeof(screen_info)];
            unsigned revision = pod_cloud_screen(current, sizeof(current));
            if (revision != previous_screen && (strcmp(current, screen_info) || showing_notice)) {
                if (strcmp(current, screen_info) || lv_label_get_text(body) != screen_info) {
                    strcpy(screen_info, current);
                    show(screen_info);
                    lv_label_set_text(heading, "Verifica dispositivo");
                }
            }
        }
        return;
    }
#endif
#ifdef POD_DIRECT
    if(visible && loading_local){
        if(waiting_local){
            if(pod_saved_start())waiting_local=false;
            else if(lv_tick_elaps(started)>2500){
                loading_local=false;
                show("POD occupato. Riprova con il tasto centrale.");
            }
            return;
        }
        int n=pod_saved_poll(&local);
        if(n<0)return;
        local_count=n;
        loading_local=false;
        fetch();
        return;
    }
#endif
    if (!visible || !request) return;
    if (!atomic_load(&complete)) {
        if (lv_tick_elaps(started) < (local_at<local_count ? 3000 : TIMEOUT_MS)) return;
        stop_request();
        remote_more=false;
        next_message("Tempo scaduto. Riprova.");
        return;
    }
    int code = status;
    pod_page_t page = code == 200 ? parse_page(response, used, &cursor, &remote_more, &incoming) : PAGE_ERROR;
    if (code != MUSE_LINK_REQ_TOO_LARGE) request = 0;
    stop_request();
    if (page == PAGE_MESSAGE) {
        has_incoming=true;
        next_message(NULL);
    } else if (page == PAGE_SKIP && ++skipped < 8) {
        fetch();
    } else if (page == PAGE_END) {
        remote_more=false;
        next_message(NULL);
    } else {
        remote_more=false;
        next_message(code == 403 ? "Accesso alla chat non consentito." :
             code == MUSE_LINK_REQ_TOO_LARGE ? "Messaggio troppo grande per il POD." :
             "Cronologia non disponibile. Riprova.");
    }
}
#endif
