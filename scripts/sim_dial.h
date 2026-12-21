/* Browser input for the headless simulator. SDL remains the renderer. */
static lv_point_t stream_point;
static bool stream_down;
int pod_offline_page(void) {
#ifdef POD_SIM_STORE
    return deck.page ? (int)deck.page : lv_tileview_get_tile_active(s_tv)==s_apps ? 7 : 0;
#else
    return deck.page;
#endif
}

/* The browser owns the console session. Send one request per tap and load
 * only display fields from the authenticated list returned to that view. */
static char model_event[224];
static pod_models_t *incoming;
static pod_result_t incoming_state;
static int expected;

bool pod_models_request(const pod_model_t *choice)
{
    free(incoming);
    incoming=NULL;
    incoming_state=MODELS_WAIT;
    snprintf(model_event,sizeof model_event,"%s",choice?choice->id:"?");
    return true;
}

const char *pod_models_event(void)
{
    static char next[224];
    strcpy(next,model_event[0]?model_event:"-");
    model_event[0]=0;
    return next;
}

void pod_models_line(char *value)
{
    if(!picker.root || picker.state!=MODELS_WAIT)return;
    if(!strcmp(value,"demo"))incoming_state=MODELS_DEMO;
    else if(!strcmp(value,"saved"))incoming_state=MODELS_SAVED;
    else if(!strcmp(value,"error"))incoming_state=MODELS_ERROR;
    else if(!strncmp(value,"list ",5)){
        int n,key;
        if(sscanf(value+5,"%4d %1d",&n,&key)!=2 || n<1 || n>512)return;
        free(incoming);
        incoming=calloc(1,sizeof *incoming+n*sizeof(pod_model_t));
        if(!incoming){incoming_state=MODELS_ERROR;return;}
        incoming->key=key!=0;
        expected=n;
    }else if(incoming && incoming->count<expected){
        char *name=strchr(value,'|');
        char *tag=name?strchr(name+1,'|'):NULL;
        if(!tag){incoming_state=MODELS_ERROR;return;}
        *name++=0;
        *tag++=0;
        pod_model_t *m=&incoming->items[incoming->count++];
        snprintf(m->id,sizeof m->id,"%.223s",value);
        snprintf(m->name,sizeof m->name,"%.127s",name);
        snprintf(m->category,sizeof m->category,"%.95s",tag);
        if(incoming->count==expected)incoming_state=MODELS_READY;
    }
}

pod_result_t pod_models_poll(pod_models_t **out)
{
    if(incoming_state==MODELS_READY){*out=incoming;incoming=NULL;}
    return incoming_state;
}

#ifdef POD_SIM_STORE
void pod_store_tilt(int x,int y);
void pod_tilt(int x,int y){pod_store_tilt(x,y);}
void pod_arcade(bool open)
{
    if(deck.page)shop_exit();
    lv_tileview_set_tile(s_tv,open?s_apps:s_face,LV_ANIM_OFF);
}
#else
// Use the same screen axes, dead zone and movement code as the real IMU.
void pod_tilt(int x, int y)
{
    static bool held;
    if (deck.page != MAZE || deck.change || deck.game.finished ||
        muse_state_asleep() || (!x && !y)) {
        held = false;
        return;
    }
    uint32_t now = deck_now();
    if (held && (int32_t)(now - deck.step_at) < 0) return;
    deck_maze_step(x/100.f, y/100.f);
    deck.step_at = now + 185;
    held = true;
}

void pod_arcade(bool open)
{
    lv_tileview_set_tile(s_tv, open ? s_apps : s_face, LV_ANIM_OFF);
    deck.direct_tools=false;
    deck_go(open ? DECK_MENU : DECK_CLOSED);
}
#endif

int pod_output_volume(void)
{
    return dial.phase == DIAL_TURN && dial.tile == s_face ? dial.level : muse_settings_volume();
}

static void stream_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point = stream_point;
    data->state = stream_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void pod_pointer(int x, int y, bool down)
{
    if (!s_indev || !dial_read_panel) return;
    dial_read_panel = stream_read;
    if (down) stream_point = (lv_point_t){x, y};
    stream_down = down;
    lv_indev_read(s_indev);
}
#ifdef POD_SIM_STORE
void pod_sim_note(int note){
    if(!model_event[0])snprintf(model_event,sizeof model_event,"~note%d",note);
}
#endif
