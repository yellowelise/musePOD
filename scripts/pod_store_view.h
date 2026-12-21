/* Native shell for installed packages. All flash and HTTP work runs off the UI task. */
#include "esp_heap_caps.h"
#include <stdlib.h>
#include "pod_lua.h"
#include "pod_tone_api.h"
extern void pod_local_active(bool);
extern bool pod_voice_toggle(void);
extern const char *pod_voice_name(void);
static const uint32_t deck_ink=0x0b1124,deck_dim=0x263452,deck_mint=0x65efc5;
enum shop_page { LIB_CLOSED, LIB_LIST, LIB_ITEM, LIB_REMOVE, LIB_WAIT, LIB_ERROR, LIB_RUN };
enum shop_action { EXIT_LIB=1, OPEN_LOCAL, OPEN_SHOP, BACK_LIB, RETRY_MORE, FILTER_LIB,
    LAUNCH_APP, INSTALL_APP, DELETE_APP, CONFIRM_DELETE, REPEAT_APP, RELOAD_LIB, PREV_FILTER, ROW_BASE=100, INPUT_BASE=200 };
static const char *const groups[]={"Tutte","Strumenti","Classici","Azione","Rompicapo","Avventure","Novita"};
static struct {
    lv_obj_t *root,*title,*value,*note,*buttons[2],*bar,*picture;
    lv_image_dsc_t image,covers[4];
    lv_obj_t *list,*spacer,*rows[4],*names[4],*subs[4],*tags[4],*art[4],*status;
    uint16_t *front;
    shop_job_t *job;
    enum shop_page page;
    int action,offset,group,visible[4],count,selected,failed,pending;
    bool remote,waiting,playing,game;
    uint32_t poked,drag,beep;
    const char *error;
} deck;
static lv_obj_t *deck_text(lv_obj_t *parent,int x,int y,const char *s,const lv_font_t *font,uint32_t color)
{
    lv_obj_t *o=lv_label_create(parent);
    lv_obj_set_style_text_font(o,font,0);
    lv_obj_set_style_text_color(o,lv_color_hex(color),0);
    lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);
    lv_label_set_text(o,s);
    lv_obj_align(o,LV_ALIGN_CENTER,x,y);
    return o;
}
#include "pod_selector.h"

static lv_obj_t *shop_text(int y,int width,const char *s,const lv_font_t *font,uint32_t color)
{
    lv_obj_t *o=deck_text(deck.root,0,y,s,font,color);
    lv_obj_set_width(o,width);
    lv_label_set_long_mode(o,LV_LABEL_LONG_DOT);
    return o;
}
static void shop_press(lv_event_t *e)
{
    int action=(int)(intptr_t)lv_event_get_user_data(e);
    if(action>=ROW_BASE && action<ROW_BASE+4)action=ROW_BASE+deck.visible[action-ROW_BASE];
    if(!deck.action)deck.action=action;
}
static lv_obj_t *shop_btn(int x,int y,int w,int h,const char *text,int action,uint32_t color)
{
    lv_obj_t *card=pod_card(deck.root,x,y,w,h,color,shop_press,action);
    lv_obj_t *label=deck_text(card,0,0,text,&lv_font_montserrat_20,color==deck_mint?deck_ink:0xffffff);
    lv_obj_set_width(label,w-10);
    lv_label_set_long_mode(label,LV_LABEL_LONG_DOT);
    return label;
}
static void shop_touch(lv_event_t *e)
{
    if(!deck.playing || !s_indev)return;
    lv_event_code_t code=lv_event_get_code(e);
    bool drag=code==LV_EVENT_PRESSING;
    if(drag && lv_tick_elaps(deck.drag)<30)return;
    lv_point_t point;lv_indev_get_point(s_indev,&point);
    deck.drag=lv_tick_get();
    pod_lua_press(drag?5:code==LV_EVENT_LONG_PRESSED?9:code==LV_EVENT_RELEASED?10:4,point.x/2,point.y/2);
}
static void shop_stop(void)
{
    if(!deck.playing)return;
    pod_lua_close();
    pod_tone_cancel();
    deck.playing=false;
    free(deck.front);deck.front=NULL;
}
static void shop_clear(enum shop_page page)
{
    deck.page=LIB_CLOSED;
    lv_obj_clean(deck.root);
    shop_stop();
    deck.page=page;
}
static void shop_error(const char *msg)
{
    shop_clear(LIB_ERROR);
    shop_text(-100,300,"App",&lv_font_montserrat_28,0xffffff);
    lv_obj_t *text=shop_text(-20,332,msg,&lv_font_montserrat_20,0xffc589);
    lv_label_set_long_mode(text,LV_LABEL_LONG_WRAP);
    shop_btn(0,83,200,58,"Riprova",RELOAD_LIB,deck_mint);
    shop_btn(0,166,146,48,"Chiudi",EXIT_LIB,deck_dim);
}
static void shop_request(int op)
{
    if(!deck.job)deck.job=heap_caps_calloc(1,sizeof *deck.job,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!deck.job){shop_error("Memoria insufficiente");return;}
    shop_clear(LIB_WAIT);
    deck.failed=0;
    deck.job->group=deck.group;
    deck.job->op=op;
    deck.job->browsing=deck.remote;
    const char *label=op==STORE_FETCH?"Apro lo Store":op==STORE_ADD?"Installazione":op==STORE_REMOVE?"Rimozione":"Le mie app";
    shop_text(-42,350,label,&lv_font_montserrat_28,0xffffff);
    shop_text(14,330,op==STORE_FETCH?"Connessione via Wi-Fi...":"Attendi un momento...",&lv_font_montserrat_20,deck_mint);
    if(op==STORE_FETCH)shop_btn(0,146,148,52,"Chiudi",EXIT_LIB,deck_dim);
    deck.waiting=store_start(deck.job);
    if(!deck.waiting)shop_error("POD occupato");
}
static void shop_image(lv_obj_t *parent,lv_image_dsc_t *d,const uint16_t *pixels,
                       int w,int h,int x,int y,int scale)
{
    *d=(lv_image_dsc_t){.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_RGB565,
        .w=w,.h=h,.stride=w*2},.data_size=w*h*2,.data=(const uint8_t *)pixels};
    lv_obj_t *o=lv_image_create(parent);
    lv_image_set_src(o,d);
    lv_image_set_antialias(o,false);
    lv_image_set_scale(o,scale);
    lv_obj_align(o,LV_ALIGN_CENTER,x,y);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);
}
static void shop_cover(lv_obj_t *parent,int slot,int k,int x,int y)
{
    if(k<0 || k>=CATALOG_MAX)return;
    uint16_t *pixels=deck.job->covers[k];
    if(!deck.job->illustrated[k]){
        /* Scripts sideloaded over USB have no package artwork. */
        for(int v=0;v<27;v++)for(int u=0;u<76;u++){
            int dx=abs(u-38),dy=abs(v-13);
            uint16_t color=dy<12 && dx<18?0x10e7:0x21ce;
            if((dy<6 && abs(dx+dy-12)<=1))color=0x5ff9;
            if(dy<=7 && abs(u-38+(v-13)/3)<=1)color=0xffde;
            if(dx>20 && (u*23+v*19)%53==0)color=0x963c;
            pixels[v*76+u]=color;
        }
    }
    if(deck.page==LIB_LIST && deck.art[slot]){
        deck.covers[slot].data=(const uint8_t *)pixels;
        lv_obj_invalidate(deck.art[slot]);
    }else{
        shop_image(parent,&deck.covers[slot],pixels,76,27,x,y,512);
        if(deck.page==LIB_LIST)deck.art[slot]=lv_obj_get_child(parent,-1);
    }
}
static void shop_space(int y)
{
    const shop_job_t *j=deck.job;
    char used[24],available[24]="--";
    snprintf(used,sizeof used,"%u KiB",store_used_kib(j));
    if(j->space_known)snprintf(available,sizeof available,"%u KiB",j->free_kib);
    deck_text(deck.root,-76,y-11,"Occupati",&lv_font_montserrat_16,0xacbfdf);
    deck_text(deck.root,76,y-11,"Liberi",&lv_font_montserrat_16,0xacbfdf);
    deck_text(deck.root,-76,y+10,used,&lv_font_montserrat_20,0xffffff);
    deck_text(deck.root,76,y+10,available,&lv_font_montserrat_20,deck_mint);
}
/* Four reusable cards cover the three visible rows and both partial edges.
 * The spacer extends native LVGL momentum scrolling as each batch arrives. */
enum { SHOP_ROW_HEIGHT=68, SHOP_LIST_HEIGHT=3*SHOP_ROW_HEIGHT };
static void shop_rows(void)
{
    static const uint32_t colors[]={0x70e2fb,0xffcc79,0xff8490,0xccafff,0x66edc4};
    int first=deck.offset/SHOP_ROW_HEIGHT;
    inventory_t *inv=deck.remote?&deck.job->remote:&deck.job->local;
    for(int i=first;i<first+4;i++){
        int slot=i%4;
        lv_obj_t *b=deck.rows[slot];
        if(i>=deck.count){
            lv_obj_add_flag(b,LV_OBJ_FLAG_HIDDEN);
            deck.visible[slot]=-1;
            continue;
        }
        int k=deck.remote?i:deck.job->indices[i];
        if(deck.visible[slot]==k)continue;
        deck.visible[slot]=k;
        listing_t *row=&inv->items[k];
        int local=app_find(&deck.job->local,row->info.id);
        lv_obj_remove_flag(b,LV_OBJ_FLAG_HIDDEN);
        lv_obj_align(b,LV_ALIGN_TOP_MID,0,i*SHOP_ROW_HEIGHT+3);
        shop_cover(b,slot,k,-101,0);
        const char *tag=!deck.remote?LV_SYMBOL_PLAY:local<0?LV_SYMBOL_DOWNLOAD:
            memcmp(row->digest,deck.job->local.items[local].digest,32)?LV_SYMBOL_REFRESH:LV_SYMBOL_OK;
        lv_label_set_text(deck.tags[slot],tag);
        lv_label_set_text(deck.names[slot],row->info.title);
        char details[64];
        snprintf(details,sizeof details,"%s / %u KiB",groups[1+row->info.category],(unsigned)(row->info.size+1023)/1024);
        lv_label_set_text(deck.subs[slot],details);
        lv_obj_set_style_text_color(deck.subs[slot],lv_color_hex(colors[row->info.category]),0);
    }
}
static void shop_scroll(lv_event_t *event)
{
    if(deck.page!=LIB_LIST)return;
    int y=lv_obj_get_scroll_y(lv_event_get_target(event));
    int first=deck.offset/SHOP_ROW_HEIGHT;
    deck.offset=y>0?y:0;
    if(first!=deck.offset/SHOP_ROW_HEIGHT)shop_rows();
}
static void shop_status(void)
{
    char status[24];
    if(deck.failed)strcpy(status,deck.failed==409?"Ricarica":"Riprova");
    else if(deck.waiting)strcpy(status,"Carico...");
    else snprintf(status,sizeof status,"%d/%d",deck.count,deck.job->total);
    lv_label_set_text(deck.status,status);
    lv_obj_set_style_text_color(deck.status,lv_color_hex(deck.failed?0xffcc79:deck_mint),0);
}
static void shop_extend(void)
{
    deck.count=deck.job->loaded;
    lv_obj_set_y(deck.spacer,deck.count*SHOP_ROW_HEIGHT-1);
    shop_rows();
    shop_status();
}
static void shop_more(void)
{
    deck.job->op=STORE_MORE;
    deck.waiting=store_start(deck.job);
    deck.failed=deck.waiting?0:503;
    shop_status();
}
static void shop_list(void)
{
    shop_clear(LIB_LIST);
    deck.count=deck.job->loaded;
    shop_text(-183,238,deck.remote?"Store":"Le mie app",&lv_font_montserrat_28,0xffffff);
    shop_btn(0,-133,188,41,groups[deck.group],FILTER_LIB,0x293d5c);
    shop_btn(-127,-133,48,41,LV_SYMBOL_LEFT,PREV_FILTER,0x293d5c);
    shop_btn(127,-133,48,41,LV_SYMBOL_RIGHT,FILTER_LIB,0x293d5c);
    shop_space(123);
    if(!deck.count){
        shop_text(-28,350,"Nessuna app",&lv_font_montserrat_20,0xffffff);
        shop_btn(0,44,220,54,deck.group?"Tutte le app":"Apri lo Store",deck.group?RELOAD_LIB:OPEN_SHOP,deck_mint);
        shop_btn(0,178,142,47,"Chiudi",EXIT_LIB,deck_dim);
        return;
    }
    shop_btn(-54,174,128,47,"Chiudi",EXIT_LIB,deck_dim);
    deck.status=shop_btn(70,174,110,47,"",RETRY_MORE,0x16243c);
    lv_obj_set_style_text_font(deck.status,&lv_font_montserrat_16,0);
    deck.list=lv_obj_create(deck.root);
    lv_obj_remove_style_all(deck.list);
    lv_obj_set_size(deck.list,398,SHOP_LIST_HEIGHT);
    lv_obj_align(deck.list,LV_ALIGN_CENTER,0,-3);
    lv_obj_set_scroll_dir(deck.list,LV_DIR_VER);
    lv_obj_remove_flag(deck.list,LV_OBJ_FLAG_SCROLL_CHAIN|LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_scrollbar_mode(deck.list,LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_width(deck.list,4,LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(deck.list,LV_OPA_COVER,LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(deck.list,lv_color_hex(deck_mint),LV_PART_SCROLLBAR);
    deck.spacer=lv_obj_create(deck.list);
    lv_obj_remove_style_all(deck.spacer);
    lv_obj_set_size(deck.spacer,1,1);
    for(int i=0;i<4;i++){
        deck.visible[i]=-1;deck.art[i]=NULL;
        lv_obj_t *b=deck.rows[i]=pod_card(deck.list,0,0,380,62,0x192640,shop_press,ROW_BASE+i);
        lv_obj_t *name=deck.names[i]=deck_text(b,63,-11,"",&lv_font_montserrat_20,0xffffff);
        lv_obj_set_width(name,152);
        lv_label_set_long_mode(name,LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_LEFT,0);
        lv_obj_t *sub=deck.subs[i]=deck_text(b,79,12,"",&lv_font_montserrat_16,deck_mint);
        lv_obj_set_width(sub,184);
        lv_label_set_long_mode(sub,LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(sub,LV_TEXT_ALIGN_LEFT,0);
        deck.tags[i]=deck_text(b,159,-10,"",&lv_font_montserrat_16,deck_mint);
    }
    int max=deck.count>3?deck.count*SHOP_ROW_HEIGHT-SHOP_LIST_HEIGHT:0;
    if(deck.offset>max)deck.offset=max;
    shop_extend();
    lv_obj_update_layout(deck.list);
    lv_obj_scroll_to_y(deck.list,deck.offset,LV_ANIM_OFF);
    lv_obj_add_event_cb(deck.list,shop_scroll,LV_EVENT_SCROLL,NULL);
}
static void shop_detail(bool confirm)
{
    shop_clear(confirm?LIB_REMOVE:LIB_ITEM);
    listing_t *row=&deck.job->choice;
    int k=app_find(&deck.job->local,row->info.id);
    bool upgrade=k>=0 && deck.remote && memcmp(row->digest,deck.job->local.items[k].digest,32);
    char info[64];
    snprintf(info,sizeof info,"%s  /  v%u  /  %u KiB",groups[row->info.category+1],
        (unsigned)row->info.version,(unsigned)(row->info.size+1023)/1024);
    shop_cover(deck.root,0,deck.selected,0,-174);
    shop_text(-121,340,row->info.title,&lv_font_montserrat_28,0xffffff);
    shop_text(-91,358,info,&lv_font_montserrat_16,deck_mint);
    lv_obj_t *desc=shop_text(-48,392,confirm?"Rimuovere l'app dal POD?":row->info.summary,&lv_font_montserrat_20,0xd4e1fc);
    lv_label_set_long_mode(desc,LV_LABEL_LONG_WRAP);
    shop_space(7);
    if(confirm)shop_btn(0,67,240,64,"Si, rimuovi",CONFIRM_DELETE,0x943552);
    else if(k<0 || upgrade)shop_btn(0,66,235,65,upgrade?"Aggiorna":"Installa",INSTALL_APP,deck_mint);
    else{
        shop_btn(-87,66,156,62,"Apri",LAUNCH_APP,deck_mint);
        shop_btn(87,66,156,62,"Rimuovi",DELETE_APP,0x74324e);
    }
    shop_btn(0,163,165,52,confirm?"Annulla":"Indietro",BACK_LIB,deck_dim);
}

static void shop_launch(void)
{
    shop_clear(LIB_RUN);
    app_info_t *a=&deck.job->choice.info;
    deck.game=a->category && strcmp(a->id,"ritmo");
    uint16_t *spare=NULL;
    if(deck.game){
        deck.front=heap_caps_calloc(GAME_PX,2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        spare=heap_caps_calloc(GAME_PX,2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!deck.front || !spare){
            free(deck.front);deck.front=NULL;free(spare);shop_error("Memoria insufficiente");return;
        }
        deck.image=(lv_image_dsc_t){.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_RGB565,
                .w=234,.h=234,.stride=468},.data=(const uint8_t *)deck.front,.data_size=GAME_PX*2};
        deck.picture=lv_image_create(deck.root);
        lv_image_set_src(deck.picture,&deck.image);
        lv_image_set_antialias(deck.picture,false);
        lv_image_set_scale(deck.picture,512);
        lv_obj_center(deck.picture);
        lv_obj_remove_flag(deck.picture,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_t *target=pod_card(deck.root,0,1,400,289,deck_ink,shop_touch,0);
        lv_obj_set_style_bg_opa(target,LV_OPA_TRANSP,0);
        lv_obj_set_style_bg_opa(target,LV_OPA_TRANSP,LV_STATE_PRESSED);
        lv_obj_remove_event_cb(target,shop_touch);
        lv_obj_add_event_cb(target,shop_touch,LV_EVENT_PRESSED,NULL);
        if(a->art==ART2_PX || !strcmp(a->id,"scudo") || !strcmp(a->id,"rimbalzo"))
            lv_obj_add_event_cb(target,shop_touch,LV_EVENT_PRESSING,NULL);
        if(a->art==ART2_PX){
            lv_obj_add_event_cb(target,shop_touch,LV_EVENT_LONG_PRESSED,NULL);
            lv_obj_add_event_cb(target,shop_touch,LV_EVENT_RELEASED,NULL);
        }
        deck.title=shop_text(-181,276,a->title,&lv_font_montserrat_20,0xffffff);
        deck.note=shop_text(-149,315,"",&lv_font_montserrat_16,deck_mint);
        shop_btn(-68,177,116,48,"App",BACK_LIB,deck_dim);
        shop_btn(68,177,116,48,"Reset",REPEAT_APP,deck_dim);
    }else{
        shop_cover(deck.root,0,deck.selected,0,-176);
        deck.title=shop_text(-123,311,a->title,&lv_font_montserrat_28,0xffffff);
        deck.value=shop_text(-75,286,"...",&lv_font_montserrat_36,deck_mint);
        bool voice=!strcmp(a->id,"voce");
        if(voice || !strcmp(a->id,"timer")){
            shop_btn(-170,-75,59,58,LV_SYMBOL_LEFT,INPUT_BASE+6,deck_dim);
            shop_btn(170,-75,59,58,LV_SYMBOL_RIGHT,INPUT_BASE+7,deck_dim);
        }
        deck.bar=lv_bar_create(deck.root);
        lv_obj_set_size(deck.bar,260,9);
        lv_obj_align(deck.bar,LV_ALIGN_CENTER,0,-30);
        lv_obj_set_style_bg_color(deck.bar,lv_color_hex(deck_mint),LV_PART_INDICATOR);
        deck.note=shop_text(0,391,"",&lv_font_montserrat_20,0xe1deff);
        for(int i=0;i<2;i++)deck.buttons[i]=shop_btn(i?86:-86,59,155,60,"",INPUT_BASE+i+1,i?deck_dim:deck_mint);
#ifndef POD_SIM_STORE
        if(voice && strcmp(pod_brand_id(),"muse") && strcmp(pod_brand_id(),"muse/live"))
            shop_btn(0,121,281,44,!strcmp(pod_voice_name(),"Disattivata")?"Attiva note a pagamento":"Disattiva note",INPUT_BASE+8,deck_dim);
#endif
        shop_btn(0,179,156,46,"Indietro",BACK_LIB,deck_dim);
    }
    deck.playing=true;
    pod_lua_open(&deck.job->choice,spare);
}
static void shop_label(lv_obj_t *o,const char *s)
{
    if(strcmp(lv_label_get_text(o),s))lv_label_set_text(o,s);
}
static void shop_render(void)
{
    pod_lua_view_t v;
    if(!pod_lua_poll(&v,&deck.front))return;
    if(deck.game){
        deck.image.data=(const uint8_t *)deck.front;
        lv_obj_invalidate(deck.picture);
        char title[68];
        snprintf(title,sizeof title,"%s    %s",deck.job->choice.info.title,v.value);
        shop_label(deck.title,title);
    }else{
        shop_label(deck.value,v.value);
        shop_label(deck.title,v.title);
        shop_label(deck.buttons[0],v.left);shop_label(deck.buttons[1],v.right);
        lv_bar_set_value(deck.bar,v.progress,LV_ANIM_OFF);
    }
    shop_label(deck.note,v.note);
    switch(v.action){
    case 1:
        muse_audio_set_volume(v.param);muse_settings_set_volume(v.param);
        muse_settings_set_speaker_on(v.param>0);break;
    case 2:
        pod_tone_cancel();
        if(!pod_tone_save(v.param))shop_label(deck.note,"Salvataggio fallito");
        break;
    case 3:
        if(pod_tone_preview_status()>0)pod_tone_cancel();
        else if(!muse_settings_speaker_on() || !muse_settings_volume() || !pod_tone_preview(v.param))
            shop_label(deck.note,"Verifica il volume");
        break;
    case 4:if(muse_settings_speaker_on())muse_voice_request_chirp();break;
    case 5:if(lv_tick_elaps(deck.poked)>3000){muse_state_poke();deck.poked=lv_tick_get();}break;
    case 7:
        if(lv_tick_elaps(deck.beep)>=90 && muse_settings_speaker_on() && muse_settings_volume()){
            pod_game_note(v.param);
            deck.beep=lv_tick_get();
        }
        break;
    case 6:if(pod_voice_toggle())shop_launch();else shop_label(deck.note,"Canale non disponibile");break;
    }
}
static void shop_exit(void)
{
    deck.pending=0;
    shop_clear(LIB_CLOSED);
    lv_obj_add_flag(deck.root,LV_OBJ_FLAG_HIDDEN);
    pod_local_active(false);
    if(!deck.waiting){free(deck.job);deck.job=NULL;}
}
static void shop_tick(lv_timer_t *timer)
{
    (void)timer;
    picker_tick();
    int action=deck.action;deck.action=0;
    if(deck.page && (muse_state_asleep() || muse_passcode_ui_covering() || muse_passcode_ui_locked_face() ||
       !lv_obj_has_flag(s_pair,LV_OBJ_FLAG_HIDDEN) || muse_voice_in_call() ||
       lv_tileview_get_tile_active(s_tv)!=s_apps))action=EXIT_LIB;
    if(action==EXIT_LIB){shop_exit();return;}
    if(deck.waiting){
        if(!store_ready()){
            if(deck.page==LIB_LIST && action && action!=RETRY_MORE)deck.pending=action;
            return;
        }
        deck.waiting=false;
        if(deck.page==LIB_CLOSED){free(deck.job);deck.job=NULL;return;}
        int code=deck.job->code;
        if(deck.job->op==STORE_MORE){
            deck.failed=code==200?0:code;
            shop_extend();
            deck.action=action?action:deck.pending;
            deck.pending=0;
        }else if(code!=200){
            shop_error(code==502?"Verifica Wi-Fi e connessione allo Store.":code==507?"Spazio insufficiente. Rimuovi una app.":
                       code==422?"Pacchetto non valido.":code==503?"Memoria insufficiente.":"Operazione non riuscita.");
        }else if(deck.job->op==STORE_ADD)shop_detail(false);
        else shop_list();
        return;
    }
    if(!action && !deck.page)return;
    if(action==OPEN_LOCAL || action==OPEN_SHOP || action==RELOAD_LIB){
        if(action!=RELOAD_LIB)deck.remote=action==OPEN_SHOP;
        deck.offset=deck.group=0;
        lv_obj_remove_flag(deck.root,LV_OBJ_FLAG_HIDDEN);
        pod_local_active(true);
        shop_request(deck.remote?STORE_FETCH:STORE_SCAN);
    }else if(action==FILTER_LIB || action==PREV_FILTER){
        deck.group=(deck.group+(action==PREV_FILTER?6:1))%7;
        deck.offset=0;
        shop_request(deck.remote?STORE_FETCH:STORE_SCAN);
    }else if(action==RETRY_MORE && deck.failed){
        if(deck.failed==409){deck.offset=0;shop_request(deck.remote?STORE_FETCH:STORE_SCAN);}
        else shop_more();
    }else if(action>=INPUT_BASE)pod_lua_press(action-INPUT_BASE,0,0);
    else if(action>=ROW_BASE && action<ROW_BASE+CATALOG_MAX){
        int k=action-ROW_BASE;
        deck.selected=k;
        deck.job->choice=(deck.remote?deck.job->remote.items:deck.job->local.items)[k];
        ESP_LOGI(TAG,"store item %s",deck.job->choice.info.id);
        shop_detail(false);
    }else if(action==BACK_LIB){
        if(deck.page==LIB_REMOVE)shop_detail(false);else shop_list();
    }else if(action==LAUNCH_APP || action==REPEAT_APP)shop_launch();
    else if(action==INSTALL_APP)shop_request(STORE_ADD);
    else if(action==DELETE_APP)shop_detail(true);
    else if(action==CONFIRM_DELETE)shop_request(STORE_REMOVE);
    else if(deck.page==LIB_RUN)shop_render();
    else if(deck.page==LIB_LIST && !deck.failed && deck.count<deck.job->total &&
            deck.offset+SHOP_LIST_HEIGHT+2*SHOP_ROW_HEIGHT>=deck.count*SHOP_ROW_HEIGHT)shop_more();
}
/* Only the two navigation glyphs live in firmware. */
static void shop_tile(lv_obj_t *b,int shop)
{
    static const char *const rows[2][16]={
        {
            "................",
            "..####..........",
            ".#wwww#.........",
            ".#wyyyy######...",
            ".#yyyyyyyyyyy#..",
            ".#y##########y#.",
            ".#y#bbbbbbbb#y#.",
            ".#y#bwwwwwwb#y#.",
            ".##############.",
            "#wmmmmmmmmmmmmm#",
            "#wmmmm#mm#mmmmc#",
            "#mmmmmmmmmmmmmc#",
            "#cmmmmm##mmmmcc#",
            ".#cccccccccccc#.",
            "..############..",
            "................"
        },{
            "................",
            "...##########...",
            "..#wwrrwwrrww#..",
            "..#wwrrwwrrww#..",
            ".#wwrrwwwwrrww#.",
            ".#wwrrwwwwrrww#.",
            "#wwrrrwwwwrrrww#",
            "#bbpppbbbbpppbb#",
            ".##ooo####ooo##.",
            "..#yyyyyyyyyy#..",
            "..#y####y###y#..",
            "..#y#wm#y#c#y#..",
            "..#y#mc#y#c#y#..",
            "..#oooooy#c#o#..",
            "..############..",
            "................"
        }
    };
    static uint16_t pixels[2][256];
    static lv_image_dsc_t images[2];
    const char *keys=".#wybmcrop";
    const uint16_t colors[]={shop?0x2928:0x11a6,0x0884,0xfffe,0xff29,0xa61f,
                              0x5ff9,0x04b6,0xfb51,0xfbc4,0xb956};
    for(int i=0;i<256;i++)
        pixels[shop][i]=colors[strchr(keys,rows[shop][i/16][i%16])-keys];
    shop_image(b,&images[shop],pixels[shop],16,16,-123,0,1024);
}
static void deck_init(void)
{
    picker_attach();
    lv_obj_set_style_bg_color(s_apps,lv_color_hex(0x070d1d),0);
    lv_obj_set_style_bg_opa(s_apps,LV_OPA_COVER,0);
    lv_obj_set_scrollbar_mode(s_apps,LV_SCROLLBAR_MODE_OFF);
    deck_text(s_apps,0,-148,"Applicazioni",&lv_font_montserrat_28,0xffffff);
    for(int i=0;i<2;i++){
        lv_obj_t *b=pod_card(s_apps,0,i?63:-52,342,100,i?0x292546:0x123737,shop_press,i?OPEN_SHOP:OPEN_LOCAL);
        shop_tile(b,i);
        deck_text(b,19,-12,i?"Store":"Le mie app",&lv_font_montserrat_28,0xffffff);
        deck_text(b,19,18,i?"Sfoglia e installa":"Disponibili offline",&lv_font_montserrat_16,i?0xd4caff:deck_mint);
        deck_text(b,142,0,LV_SYMBOL_RIGHT,&lv_font_montserrat_20,i?0xd4caff:deck_mint);
    }
    deck.root=lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(deck.root);
    lv_obj_set_size(deck.root,466,466);
    lv_obj_center(deck.root);
    lv_obj_set_style_bg_color(deck.root,lv_color_hex(deck_ink),0);
    lv_obj_set_style_bg_opa(deck.root,LV_OPA_COVER,0);
    lv_obj_remove_flag(deck.root,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(deck.root,LV_OBJ_FLAG_HIDDEN|LV_OBJ_FLAG_CLICKABLE);
    lv_timer_create(shop_tick,32,NULL);
}
