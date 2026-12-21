/* SDL transport for the shared LVGL reader. All state belongs to this display.
 * The server returns a bounded page in newest-first order, never commands. */
static lv_obj_t *tabs[2];
static int selected;
static unsigned ticket;

static void stop_request(void) { request = 0; }

static void fetch(void)
{
    if (!++ticket) ++ticket;
    request = ticket;
    for (int i = 0; i < 2; ++i)
        lv_obj_set_style_bg_color(tabs[i], lv_color_hex(i == selected ? 0x8056c7 : 0x272235), 0);
    show("Caricamento...");
}

static void switch_chat(lv_event_t *event)
{
    if (!visible) return;
    int next = lv_event_get_target(event) == tabs[1];
    if (selected == next) return;
    selected = next;
    clear_history();
    fetch();
}

static void build_chat_tabs(void)
{
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *button = tabs[i] = lv_button_create(tile);
        lv_obj_set_size(button, i ? 116 : 80, 36);
        lv_obj_align(button, LV_ALIGN_TOP_MID, i ? 44 : -62, 28);
        lv_obj_set_style_radius(button, 18, 0);
        lv_obj_set_style_shadow_width(button, 0, 0);
        lv_obj_t *label = lv_label_create(button);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(label, lv_color_white(), 0);
        lv_label_set_text_static(label, i ? "Principale" : "POD");
        lv_obj_center(label);
        lv_obj_add_event_cb(button, switch_chat, LV_EVENT_SHORT_CLICKED, NULL);
    }
}

void muse_latest_reply_tick(void) {}

void sim_history_state(FILE *out)
{
    fprintf(out, "%u %s %d %d\n", visible ? ticket : 0, selected ? "main" : "pod",
            count, count ? index_now + 1 : 0);
}

bool sim_history_read(FILE *in, unsigned id, int rows)
{
    if (rows < -3 || rows > HISTORY_LIMIT) return false;
    bool accept = visible && ticket == id;
    if (accept) clear_history();
    for (int i = 0; i < rows; ++i) {
        unsigned char header[3];
        if (fread(header, 1, 3, in) != 3) return false;
        size_t n = (header[1] << 8) | header[2];
        char discard[sizeof(messages[0].text)];
        char *dest = accept ? messages[i].text : discard;
        if (n >= sizeof(discard) || fread(dest, 1, n, in) != n) return false;
        if (accept) {
            dest[n] = 0;
            messages[i].user = (header[0] & 1) != 0;
            if(header[0] & 128){
                char *end=memchr(dest,0,n);
                if(!end || end-dest >= (ptrdiff_t)sizeof messages[i].provider)return false;
                strcpy(messages[i].provider,dest);
                memmove(dest,end+1,n-(size_t)(end-dest));
            }
            prepare_text(&messages[i]);
        }
    }
    if (accept) {
        more = false;
        count = rows > 0 ? rows : 0;
        show(rows == -3 ? "Modalita demo. Apri Il mio Muse per leggere la tua chat." :
             rows == -2 ? "Muse non connesso. Riprova con il tasto centrale." :
             rows == -1 ? "Cronologia non disponibile. Riprova." :
             !count ? "Nessun messaggio in questa chat." : NULL);
    }
    return true;
}
