"""Install the TriviaPOD reader in the build tree. Keep upstream and SDL UI intact."""
from pathlib import Path
import json
import os
from brands import with_brands
from dial import with_dial
from lua_build import install as install_lua
from face import compact_home, face_layout, replace_once

root = Path.home() / 'musepod/sdk/esp32/components/muse'
source = Path(__file__).parent
direct = os.getenv('MUSEPOD_HOSTED') != '1'


def write(path, data):
    if not path.exists() or path.read_text() != data:
        path.write_text(data)


# Enable the fifth text size for both clean and incremental IDF builds.
for config in ('devices/sdkconfig.muse-m5stack-triviapod', 'build-muse-m5stack-triviapod/sdkconfig'):
    path = root.parents[1] / config
    if path.exists():
        # Live calls are optional at runtime. Keep notes as the initial choice.
        option = 'CONFIG_MUSE_REALTIME_VOICE=y' if direct else '# CONFIG_MUSE_REALTIME_VOICE is not set'
        if option not in path.read_text().splitlines():
            data = [s for s in path.read_text().splitlines() if not s.startswith(
                ('CONFIG_MUSE_REALTIME_VOICE=', '# CONFIG_MUSE_REALTIME_VOICE is not set'))]
            write(path, '\n'.join(data+[option])+'\n')
        feature = 'CONFIG_LV_FONT_MONTSERRAT_36'
        data = path.read_text()
        if feature + '=y' not in data.splitlines():
            lines = [line for line in data.splitlines() if line != f'# {feature} is not set'
                     and not line.startswith(feature + '=')]
            write(path, '\n'.join(lines + [feature + '=y', '']))


def insert(file, original, replacement):
    path = root / file
    data = path.read_text()
    if replacement in data:
        return
    if data.count(original) != 1:
        raise RuntimeError(f'Unexpected SDK in {path}')
    write(path, data.replace(original, replacement))


insert('Kconfig', '    config CAPABILITIES_REGISTRY\n        bool\n',
       '    config CAPABILITIES_REGISTRY\n        bool\n        default y if MUSE_BOARD_M5STACK_TRIVIAPOD\n')

# The connected TriviaPOD has about 32 KiB of internal RAM free at idle.
# Its avatar task, download and decoder use PSRAM. Reserve 24 KiB internally
# and keep both transport DMA checks and the decoder's PSRAM reserve.
insert('../../main/avatar_sync.c',
       '           heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < 48 * 1024 ||',
       '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_SPIRAM_FETCH_INSTRUCTIONS && CONFIG_SPIRAM_RODATA && CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM
           heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < 24 * 1024 ||
#else
           heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < 48 * 1024 ||
#endif''')

# The still and the clip manifest must pick the same appearance to share the
# SDK's source key. Prefer the dark AMOLED artwork, like the simulator.
insert('../../main/avatar_identity.c', '#include "avatar_identity.h"',
       '#include "avatar_identity.h"\n#ifdef ESP_PLATFORM\n#include "sdkconfig.h"\n#endif')
insert('../../main/avatar_identity.c',
       '    static const char *const appearances[] = {"light", "dark"};',
       '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
    static const char *const appearances[] = {"dark", "light"};
#else
    static const char *const appearances[] = {"light", "dark"};
#endif''')

# The 6 KiB decoder stack must stay in main SRAM for SIMD. Its pictures
# and reference frames live in PSRAM. After stack allocation allow a 2 KiB
# margin above the 16 KiB DMA reserve, and defer playback during a swipe.
insert('muse_avatar_motion.c', '#define RESERVE (1024*1024)', '''#define RESERVE (1024*1024)
#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
extern atomic_bool pod_avatar_scrolling;
#define MOTION_INTERNAL_MIN (18*1024)
#else
#define MOTION_INTERNAL_MIN (48*1024)
#endif''')
insert('muse_avatar_motion.c', 'heap_caps_get_free_size(MUSE_SIMD_CAPS)<48*1024',
       'heap_caps_get_free_size(MUSE_SIMD_CAPS)<MOTION_INTERNAL_MIN')
insert('muse_avatar_motion.c', 'bool paused=muse_state_asleep() ||',
       '''bool paused=
#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
                    atomic_load(&pod_avatar_scrolling) ||
#endif
                    muse_state_asleep() ||''')

# Use the SDK's compact MP3 queue only. Keep the full microphone and PCM
# buffers for calls. The chat session owns this memory even between turns.
insert('muse_chat_session.cpp', '#define MP3_BUF (512 * 1024)', '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
#define MP3_BUF (128 * 1024)
#else
#define MP3_BUF (512 * 1024)
#endif''')

# Every loop reopens H.264. Budget for the installed resolution (one
# reference, current picture, RGB frames and scratch), retaining the 1 MiB
# reserve for networking even when the Live session is up.
insert('muse_avatar_motion.c', 'if(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)<RESERVE+768*1024 ||',
       '''size_t decoder_budget=768*1024;
#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
            if(pack.width<=192 && pack.height<=192)decoder_budget=512*1024;
#endif
            if(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)<RESERVE+decoder_budget ||''')

# Allocation pressure is transient. Exit through the worker's one-second
# backoff, retaining the displayed frame. Still reject malformed packs.
motion = 'muse_avatar_motion.c'
insert(motion, 'binding[32],muse_avatar_pack_t *p) {',
       'binding[32],muse_avatar_pack_t *p,bool *retry) {\n    *retry=false;')
insert(motion, '    ok=data && fread(data,1,size,f)==size && !ferror(f);',
       '''    if(ok && !data)*retry=true;
    ok=data && fread(data,1,size,f)==size && !ferror(f);''')
insert(motion, '''            bytes=load_pack(source,binding,&pack);
            if(!bytes) {atomic_store(&s_failed,true);break;}''',
       '''            bool retry;
            bytes=load_pack(source,binding,&pack,&retry);
            if(!bytes) {if(!retry)atomic_store(&s_failed,true);break;}''')
for allocation in ('scratch', 'dec'):
    insert(motion, 'if(!'+allocation+') {atomic_store(&s_failed,true);break;}',
           'if(!'+allocation+') break;')
insert(motion, 'if(result!=MUSE_VDEC_PICTURE) {atomic_fetch_add(&s_errors,1);',
       '''if(result!=MUSE_VDEC_PICTURE && muse_vdec_no_memory(dec))break;
        if(result!=MUSE_VDEC_PICTURE) {atomic_fetch_add(&s_errors,1);''')
insert(motion, 'pic->c_stride<w/2) return NULL;',
       'pic->c_stride<w/2) {atomic_store(&s_failed,true);return NULL;}')
insert(motion, 'if(!f) {atomic_store(&s_failed,true);break;}', 'if(!f) break;')

# The SDK normally swaps the two keys in live builds. Keep blue as talk and
# yellow as mute/hang-up, including the pins and the on-screen icons.
anchor = '#if CONFIG_MUSE_REALTIME_VOICE || CONFIG_MUSE_GADGET_BLE_AUDIO || CONFIG_MUSE_GADGET_BLE_STANDALONE'
insert('boards/board_m5stack_stopwatch.c', anchor,
       '#if (CONFIG_MUSE_REALTIME_VOICE && !CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD) || CONFIG_MUSE_GADGET_BLE_AUDIO || CONFIG_MUSE_GADGET_BLE_STANDALONE')
insert('muse_settings.c','static atomic_bool s_voice_notes;', '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
static atomic_bool s_voice_notes = true;
#else
static atomic_bool s_voice_notes;
#endif''')
anchor = '    note(list, "Off: hold yellow to talk live, release to listen; blue ends the call. On: hold yellow to send a voice note. Applies to the next call.");'
insert('muse_settings_ui.c',anchor,'''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD
    note(list, "Muse: disattiva per parlare in diretta. Tieni premuto il blu per parlare o rispondere. Il giallo chiude la chiamata. OpenRouter usa sempre note.");
#else
''' + anchor + '''
#endif''')

# Pin the chosen voice destination before capture. A cloud note must never
# start the SDK's live stream or enter its queue of notes to send later.
voice = (root / 'muse_voice.c').read_text()
if direct:
    for name in ('pod_tone_api.h','pod_tone.h','pod_tone_player.h'):
        write(root / name,(source / name).read_text())
    anchor = 'static void run_call(bool ptt, size_t waking_chunks)\n{'
    voice = replace_once(voice,anchor,'#include "pod_tone_player.h"\n' + anchor + '''
    const int live_profile=pod_tone_get();
    tone_begin(&tone_stream,live_profile);''')
    anchor = '        if (n) muse_vc_gate_playout(&c.gate, out, n, now, CALL_SPEAKER_LAG_US);'
    voice = replace_once(voice,anchor,'''        if (live_profile) {
            if (flushed || c.hung_up || (ptt && (c.held || c.release_until))) {
                if (tone_stream.tail || flushed) tone_begin(&tone_stream,live_profile);
            }
            if (!c.hung_up && !(ptt && (c.held || c.release_until)))
                n=tone_process(&tone_stream,out,n,MUSE_AUDIO_CHUNK);
        }
''' + anchor)
    anchor = '            size_t n = muse_voice_call_read(out, MUSE_AUDIO_CHUNK, &flushed);'
    voice = replace_once(voice,anchor,anchor+'''
            if (flushed) tone_begin(&tone_stream,live_profile);
            n=tone_process(&tone_stream,out,n,MUSE_AUDIO_CHUNK);''')
    anchor = '            if (s_chirp || s_mp3test || s_loopback) {'
    voice = replace_once(voice,anchor,'''            if (tone_request>0) {
                claim_audio(true);
                tone_play_sample();
            }
''' + anchor)
    voice = replace_once(voice,'    return !muse_settings_voice_notes();','''    extern bool pod_live_enabled(void);
    return pod_live_enabled();''')
    voice = voice.replace('return "Hold to talk";','return "Tieni il blu";').replace('return "Ending call";','return "Chiusura";')
    voice = voice.replace('"Hold yellow to talk"','"Premi il blu per parlare"').replace('"Call ended"','"Chiamata chiusa"')
    voice = voice.replace('"Connecting to Muse..."','"Connessione a Muse..."')
    voice = voice.replace('return "Release";','return "Rilascia";').replace('return "HOLD TO\\nINTERRUPT";','return "Interrompi";').replace('return "HOLD TO\\nTALK";','return "Parla";')
voice = replace_once(voice, 'static void go_live(void)\n{', '''extern int pod_voice_route(char *, unsigned *);
extern bool pod_submit_audio(int16_t *, size_t, const char *, unsigned);
static char pod_destination[224];
static unsigned pod_owner;
static void go_live(void)
{
    if (pod_destination[0]) return;''')
voice = replace_once(voice, 'static bool can_record(void)\n{', '''static bool can_record(void)
{
    int channel = pod_voice_route(pod_destination, &pod_owner);
    if (channel < 0) { go_idle("Voce sospesa. Verifica Strumenti."); return false; }
    if (channel > 0) {
        if (!muse_wifi_connected()) { go_idle("Wi-Fi non disponibile"); return false; }
        s_rec = heap_caps_malloc(MAX_FRAMES * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!s_rec) { go_idle("Memoria insufficiente"); return false; }
        return true;
    }''')
voice = replace_once(voice, '        pending_down = finish_note();', '''        if (pod_destination[0]) {
            bool valid = !s_capture_failed && s_rec && s_rec_n >= NOTE_MIN_RECORD_FRAMES;
            if (valid) {
                int16_t *samples = s_rec;
                s_rec = NULL;
                go_idle("Invio a OpenRouter...");
                if (!pod_submit_audio(samples, s_rec_n, pod_destination, pod_owner)) go_idle("POD occupato");
            } else {
                drop_rec();
                go_idle("Nota troppo breve o interrotta");
            }
            pre_reset();
            continue;
        }
        pending_down = finish_note();''')
# Native Muse advances its caption with the number of frames consumed,
# including silence used for reading pace. Keep polling for interruptions.
anchor = 'static bool hatch_reply(bool *delivered, const char *opening)'
voice = replace_once(voice, anchor, 'extern bool pod_reply_held(void);\n' + anchor)
anchor = '        size_t n = muse_hatch_turn_read(buf, MUSE_AUDIO_CHUNK, speaking || done ? 0 : 20);'
voice = replace_once(voice, anchor, '''        if ((speaking || replied) && pod_reply_held()) {
            muse_state_set_level(0);
            if (speaking) muse_audio_write(silence, MUSE_AUDIO_CHUNK);
            else vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
''' + anchor)
start = voice.index('    if (!played) {', voice.index('static bool hatch_reply('))
end = voice.index('    atomic_store(&s_reply_waiting, false);\n    return false;', start)
voice = voice[:start] + '''    int remaining = played ? REPLY_COMPLETE_HOLD_MS : 2500;
    while (remaining > 0) {
        if (got_event(MUSE_PTT_DOWN)) {
            ESP_LOGI(TAG, "reply interrupted after completion");
            atomic_store(&s_reply_waiting, false);
            muse_hatch_turn_cancel();
            muse_state_set_progress(0);
            muse_state_set_level(0);
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(REPLY_COMPLETE_POLL_MS));
        if (!pod_reply_held()) remaining -= REPLY_COMPLETE_POLL_MS;
    }
''' + voice[end:]
write(root / 'pod_voice.c', voice)
# Typed Muse turns normally go only to USB. Use the complete message when
# available and the accumulated stream otherwise. Spoken turns keep the SDK's
# playback cursor and never enter the timed text pager.
guard = '#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH'
# Narrow letters can put more than 400 bytes on a nine-line circular page.
# Keep full page buffers in PSRAM, preserving the SDK's short event previews.
anchor = '#define MUSE_CAPTION_MAX 400\n#define MUSE_CAPTION_BSS\n'
insert('muse_state.h', anchor, guard + '''
#include "esp_attr.h"
#define MUSE_CAPTION_MAX 1024
#define MUSE_CAPTION_BSS EXT_RAM_BSS_ATTR
#else
''' + anchor + '#endif\n')
anchor = 'bool muse_hatch_caption_at(const char *text, size_t at, char *out, size_t cap)\n{'
insert('muse_chat_text.c', anchor, anchor + '\n' + guard + '''
    extern bool pod_caption_at(const char *, size_t, char *, size_t, bool);
    if (cap >= MUSE_CAPTION_MAX && s_caption_px > 0)
        return pod_caption_at(text, at, out, cap, true);
#endif''')
anchor = 'static void message_done(int i, const char *final_text)\n{'
insert('muse_chat_session.cpp', anchor, guard + '''
extern "C" void pod_reply_show(const char *);
#endif
''' + anchor)
anchor = '        size_t n = m.console_bytes;'
insert('muse_chat_session.cpp', anchor, anchor + '\n' + guard + '''
        const char *pod_answer = final_text && *final_text ? final_text :
            (m.len && s_turn.texts ? s_turn.texts + i * TEXT_MAX : nullptr);
        if (pod_answer && *pod_answer) pod_reply_show(pod_answer);
#endif''')
insert('CMakeLists.txt', '        "muse_voice.c"', '        "${pod_voice_source}"')
cmake = root / 'CMakeLists.txt'
if 'set(pod_voice_source ' not in cmake.read_text():
    write(cmake, '''set(pod_voice_source "muse_voice.c")
if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
    set(pod_voice_source "pod_voice.c")
endif()
''' + cmake.read_text())

# Reuse the optional leftmost reading tile, including the SDK's sleep, page
# dots and swipe handling. Do not enable the single-reply storage backend.
ui = face_layout((root / 'muse_ui.c').read_text(), root)
if direct:
    start = ui.index('        const muse_button_hint_t *t = &muse_board->talk_hint')
    end = ui.index('        lv_obj_add_flag(s_talk_hint_lbl',start)
    ui = ui[:start]+'''        s_talk_hint_lbl = make_label(scr, &lv_font_montserrat_16, 0x85cbff);
        s_end_hint_lbl = make_label(scr, &lv_font_montserrat_16, 0xffdc55);
        lv_obj_align(s_talk_hint_lbl, LV_ALIGN_CENTER, 140, -109);
        lv_obj_align(s_end_hint_lbl, LV_ALIGN_CENTER, -140, -109);
        lv_label_set_text(s_end_hint_lbl, "Chiudi");
''' + ui[end:]
    ui = replace_once(ui,'    bool server_text = presence > MUSE_PRESENCE_IDLE && s_presence_text[0];',
        '''    if (presence == MUSE_PRESENCE_APPROVAL) name = "Conferma";
    else if (name == MODE_NAMES[MUSE_MODE_IDLE] && !strcmp(pod_brand_id(),"muse/live")) name = "Muse Live";
    bool server_text = presence > MUSE_PRESENCE_IDLE && presence != MUSE_PRESENCE_APPROVAL && s_presence_text[0];''')
    anchor = '    muse_state_presence(&s_presence, s_presence_text, sizeof(s_presence_text), &s_presence_version);'
    ui = replace_once(ui, 'static void update_status(muse_mode_t mode, float now)',
        (source / 'pod_approval.h').read_text() + '\nstatic void update_status(muse_mode_t mode, float now)')
    ui = replace_once(ui, anchor, anchor + '''
    pod_approval_update(s_presence == MUSE_PRESENCE_APPROVAL, muse_voice_in_call(), mode);''')
    for name in ('pod_archive.h', 'pod_saved_turns.h'):
        write(root / '../../main' / name, (source / name).read_text())
    ui = replace_once(ui, '        s_image_dsc.data = NULL;', '''        s_image_dsc.data = NULL;
#ifdef ESP_PLATFORM
        extern void pod_photo_closed(void);
        pod_photo_closed();
#endif''')
write(root / 'pod_avatar.h', (source / 'pod_avatar.h').read_text())
ui = replace_once(ui, 'static bool s_avatar_visible;',
                  'static bool s_avatar_visible;\n#include "pod_avatar.h"')
ui = replace_once(ui, 's_tv = lv_tileview_create(scr);', '''s_tv = lv_tileview_create(scr);
#if CONFIG_MUSE_AVATAR_SYNC
        lv_obj_add_event_cb(s_tv, pod_avatar_scroll, LV_EVENT_SCROLL_BEGIN, NULL);
        lv_obj_add_event_cb(s_tv, pod_avatar_scroll, LV_EVENT_SCROLL_END, NULL);
#endif''')
ui = replace_once(ui, 'personal = muse_avatar_blit_transform(', 'personal = pod_avatar_blit(')
if ui.count('muse_latest_reply_build(') != 1 or 'muse_latest_reply_tick();' not in ui:
    raise RuntimeError('Unexpected SDK reading tile')
ui = ui.replace('CONFIG_MUSE_LATEST_REPLY', '1').replace('"latest_reply"', '"history"')
write(root / 'pod_history_ui.c', with_dial(with_brands(ui, root), root))
write(root / 'pod_home.c', compact_home((root / 'muse_home.c').read_text()))
insert('CMakeLists.txt', '        list(APPEND srcs "muse_home.c" "muse_type.c" "muse_touch.c"',
       '''        if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
            list(APPEND srcs "pod_home.c")
        else()
            list(APPEND srcs "muse_home.c")
        endif()
        list(APPEND srcs "muse_type.c" "muse_touch.c"''')
write(root / 'pod_history.c', (source / 'pod_history.c').read_text())
write(root / 'pod_history_page.h', (source / 'pod_history_page.h').read_text())
write(root / '../../main/pod_cloud.c', (source / ('pod_direct.c' if direct else 'pod_cloud.c')).read_text())
write(root / 'pod_endpoint.h', '#define POD_DIRECT 1\n#define POD_LUA 1\n' if direct else '/* hosted */\n')
install_lua(root,source,write,direct)
insert('CMakeLists.txt','idf_component_register(\n    SRCS ${srcs}',
       'include("${CMAKE_CURRENT_LIST_DIR}/pod_lua.cmake")\nidf_component_register(\n    SRCS ${srcs}')
models = [['muse','Muse','Predefinito',''], *json.loads((source.parent/'cloud/models.json').read_text())]
models.append(['black-forest-labs/flux.2-klein-4b','FLUX.2 Klein 4B','Immagini',''])
write(root / '../../main/pod_catalog.h', ''.join(
    '    {' + ','.join(json.dumps(s, ensure_ascii=False) for s in row) +
    ', ' + ('true' if row[0]=='google/gemini-2.5-flash-lite' else 'false') +
    ', ' + ('true' if row[2]=='Immagini' else 'false') + '},\n' for row in models))
write(root / '../../main/pod_models.h', (source / 'pod_models.h').read_text())
insert('../../main/CMakeLists.txt', '    list(APPEND GADGET_SRCS "muse_glue.c")', '''    list(APPEND GADGET_SRCS "muse_glue.c")
    if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
        list(APPEND GADGET_SRCS "pod_cloud.c")
    endif()''')
insert('muse_input.c','        muse_hatch_text_turn(s_chat);   /* frees it */', '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
        extern void pod_cloud_text(char *text);
        pod_cloud_text(s_chat);
#else
        muse_hatch_text_turn(s_chat);   /* frees it */
#endif''')
insert('muse_input.c','            if (line && whole && muse_local_press_console(line)) {', '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
            extern bool pod_cloud_wired(const char *line);
            if (line && whole && pod_cloud_wired(line)) {
                /* The physical USB connection is the only provisioning path. */
            } else
#endif
            if (line && whole && muse_local_press_console(line)) {''')
insert('CMakeLists.txt', '        list(APPEND srcs "muse_ui.c")', '''        if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
            list(APPEND srcs "pod_history_ui.c" "pod_history.c")
        else()
            list(APPEND srcs "muse_ui.c")
        endif()''')
if 'pod_history_forget();' not in (root / 'muse_app.c').read_text():
    insert('muse_app.c', 'void muse_account_forget(void)\n{', '''void muse_account_forget(void)
{
#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
    extern void pod_history_forget(void);
    pod_history_forget();
#endif''')
insert('muse_app.c','    pod_history_forget();','''    pod_history_forget();
    extern void pod_cloud_forget(void);
    pod_cloud_forget();''')
