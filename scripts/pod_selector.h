/* Shared LVGL controls. Requests and confirmations are asynchronous on both targets. */
#include "pod_models.h"
#ifdef ESP_PLATFORM
#include "pod_endpoint.h"
#endif
static struct {
    lv_obj_t *root;
    pod_models_t *list;
    pod_result_t state;
    int first;
    bool saving, dirty, close;
} picker;

static lv_obj_t *pod_card(lv_obj_t *parent,int x,int y,int w,int h,uint32_t color,
                          lv_event_cb_t callback,int action)
{
    lv_obj_t *obj=lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj,w,h);
    lv_obj_align(obj,LV_ALIGN_CENTER,x,y);
    lv_obj_set_style_bg_opa(obj,LV_OPA_COVER,0);
    lv_obj_set_style_bg_color(obj,lv_color_hex(color),0);
    lv_obj_set_style_bg_color(obj,lv_color_hex(0x415072),LV_STATE_PRESSED);
    lv_obj_set_style_radius(obj,20,0);
    lv_obj_add_event_cb(obj,callback,LV_EVENT_SHORT_CLICKED,(void *)(intptr_t)action);
    return obj;
}

static void picker_start(const pod_model_t *item)
{
    picker.saving=item!=NULL;
    picker.state=pod_models_request(item)?MODELS_WAIT:MODELS_ERROR;
    picker.dirty=true;
}

static void picker_tap(lv_event_t *event)
{
    int action=(int)(intptr_t)lv_event_get_user_data(event);
    if(picker.dirty || picker.close)return;
    if(action==-1){picker.close=true;return;}
    if(action==-2){picker_start(NULL);return;}
    if(picker.state!=MODELS_READY)return;
    if(action<0){
        picker.first+=action==-3?-3:3;
        picker.dirty=true;
        return;
    }
    const pod_model_t *item=&picker.list->items[action];
    if(!strcmp(item->id,pod_brand_id()))picker.close=true;
    else if(!action || picker.list->key || !strcmp(item->id,"muse/live"))picker_start(item);
}

static void picker_open(lv_event_t *event)
{
    (void)event;
    if(picker.root || muse_passcode_ui_locked_face() || muse_passcode_ui_covering() ||
       muse_voice_in_call() || lv_tileview_get_tile_active(s_tv)!=s_face)return;
    picker.root=lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(picker.root);
    lv_obj_remove_flag(picker.root,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(picker.root,466,466);
    lv_obj_center(picker.root);
    lv_obj_set_style_bg_color(picker.root,lv_color_hex(0x070d1d),0);
    lv_obj_set_style_bg_opa(picker.root,LV_OPA_COVER,0);
    picker_start(NULL);
#ifdef ESP_PLATFORM
    ESP_LOGI(TAG,"POD models open");
#endif
}

static void picker_attach(void)
{
    lv_obj_t *launch=lv_obj_create(s_face);
    lv_obj_remove_style_all(launch);
    lv_obj_set_size(launch,66,66);
    lv_obj_align_to(launch,brand_view,LV_ALIGN_CENTER,0,0);
    lv_obj_remove_flag(launch,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(launch,picker_open,LV_EVENT_SHORT_CLICKED,NULL);
}

static void picker_button(int x,int y,int w,const char *label,int action)
{
    lv_obj_t *b=pod_card(picker.root,x,y,w,50,deck_dim,picker_tap,action);
    deck_text(b,0,0,label,&lv_font_montserrat_20,0xffffff);
}

static void picker_draw(void)
{
    lv_obj_clean(picker.root);
    deck_text(picker.root,0,-175,"Modelli AI",&lv_font_montserrat_28,0xffffff);
    picker_button(0,170,134,"Chiudi",-1);
    if(picker.state!=MODELS_READY){
        const char *msg=
#ifdef POD_DIRECT
                        picker.state==MODELS_ERROR?"POD occupato o salvataggio\nnon riuscito.":
#else
                        picker.state==MODELS_PAIR?"Associa il POD alla console\npod.pubblica.app\nvia USB per usare OpenRouter.":
                        picker.state==MODELS_DEMO?"Apri Il mio Muse e associa\nil simulatore alla console.":
                        picker.state==MODELS_ERROR?"Console non disponibile\no richiesta non confermata.":
#endif
                        picker.saving?"Cambio modello...":"Caricamento...";
        deck_text(picker.root,0,-24,msg,&lv_font_montserrat_20,0xd4e1fc);
        if(picker.state==MODELS_ERROR || picker.state==MODELS_PAIR)picker_button(0,78,158,"Riprova",-2);
        return;
    }
    const pod_models_t *list=picker.list;
    deck_text(picker.root,0,-139,
#ifdef POD_DIRECT
              list->key?"OpenRouter diretto":"Imposta la chiave via USB",
#else
              list->key?"OpenRouter":"Configura la chiave sul web",
#endif
              &lv_font_montserrat_16,list->key?deck_mint:0xffbe76);
    for(int i=picker.first;i<list->count && i<picker.first+3;++i){
        const pod_model_t *item=&list->items[i];
        bool active=!strcmp(item->id,pod_brand_id());
        lv_obj_t *row=pod_card(picker.root,0,-80+(i-picker.first)*69,340,62,
                              active?0x12443f:0x192640,picker_tap,i);
        lv_obj_t *img=lv_image_create(row);
        lv_image_set_src(img,brand_for(item->id));
        lv_obj_align(img,LV_ALIGN_LEFT_MID,14,0);
        lv_obj_remove_flag(img,LV_OBJ_FLAG_CLICKABLE);
        for(int k=0;k<2;++k){
            lv_obj_t *t=deck_text(row,0,0,k?item->category:item->name,
                k?&lv_font_montserrat_16:&lv_font_montserrat_20,k?0xa9bad6:0xffffff);
            lv_label_set_long_mode(t,LV_LABEL_LONG_DOT);
            lv_obj_set_style_text_align(t,LV_TEXT_ALIGN_LEFT,0);
            lv_obj_set_size(t,232,k?21:26);
            lv_obj_align(t,LV_ALIGN_LEFT_MID,60,k?13:-10);
        }
        if(active)deck_text(row,140,0,LV_SYMBOL_OK,&lv_font_montserrat_20,deck_mint);
        else if(i && !list->key && strcmp(item->id,"muse/live"))deck_text(row,140,0,LV_SYMBOL_CLOSE,&lv_font_montserrat_20,0xffbe76);
    }
    if(picker.first>0)picker_button(-110,123,72,LV_SYMBOL_LEFT,-3);
    if(picker.first+3<list->count)picker_button(110,123,72,LV_SYMBOL_RIGHT,-4);
    lv_label_set_text_fmt(deck_text(picker.root,0,119,"",&lv_font_montserrat_20,0xd4e1fc),
                          "%d / %d",picker.first/3+1,(list->count+2)/3);
}

static void picker_tick(void)
{
#ifdef ESP_PLATFORM
    static bool synced;
    extern bool pod_models_sync(void);
    if(!synced && !picker.root
#ifndef POD_DIRECT
       && lv_tick_get()>12000 && muse_wifi_connected()
#endif
    )
        synced=pod_models_sync();
#endif
    if(!picker.root)return;
    if(picker.state==MODELS_WAIT){
        pod_models_t *list=NULL;
        pod_result_t state=pod_models_poll(&list);
        if(state!=MODELS_WAIT){
            picker.state=state;
            free(picker.list);
            picker.list=list;
            picker.first=0;
            if(state==MODELS_READY){
                for(int i=0;i<list->count;++i)
                    if(!strcmp(list->items[i].id,pod_brand_id()))picker.first=i-i%3;
            }
            if(state==MODELS_SAVED)picker.close=true;
            picker.dirty=true;
#ifdef ESP_PLATFORM
            ESP_LOGI(TAG,"POD models status=%d rows=%d",state,list?list->count:0);
#endif
        }
    }
    if(picker.close || muse_state_asleep() || muse_passcode_ui_covering() ||
       muse_passcode_ui_locked_face() || !lv_obj_has_flag(s_pair,LV_OBJ_FLAG_HIDDEN) ||
       muse_voice_in_call() || deck.page || lv_tileview_get_tile_active(s_tv)!=s_face){
        lv_obj_delete(picker.root);
        free(picker.list);
        memset(&picker,0,sizeof picker);
#ifdef ESP_PLATFORM
        ESP_LOGI(TAG,"POD models closed");
#endif
    }else if(picker.dirty){
        picker_draw();
        picker.dirty=false;
    }
}
