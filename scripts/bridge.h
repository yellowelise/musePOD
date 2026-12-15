/* Framebuffer bridge for the Muse SDL simulator, one request per frame. */
#include <unistd.h>
static FILE *frames;
void pod_brand_set(const char *id);
void pod_pointer(int x, int y, bool down);
int pod_output_volume(void);
static void stream_touch(char *path, bool tap)
{
    bool release = tap;
    char *tail = NULL;
    for (char *p = strtok_r(path, ";", &tail); p; p = strtok_r(NULL, ";", &tail)) {
        int x, y;
        if (!strcmp(p,"up")) { release = true; break; }
        if (sscanf(p,"%d,%d",&x,&y) != 2 || x < 0 || y < 0 || x >= 466 || y >= 466) break;
        pod_pointer(x, y, true);
        render_for(tap ? 80 : 24, false);
        if (tap) break;
    }
    if (!release) return;
    pod_pointer(0, 0, false);
    render_for(80, false);
}
void sim_history_state(FILE *out);
bool sim_history_read(FILE *in, unsigned id, int rows);
static int pod_init(void) {
    frames = fdopen(dup(STDOUT_FILENO), "wb");
    if (!frames || dup2(STDERR_FILENO, STDOUT_FILENO) < 0) return 1;
    return 0;
}
static int stream_pod(void) {
    static unsigned char pixels[466*466*4];
    static unsigned char rgb[466*466*3];
    char line[1024];
    while (!s_quit && fgets(line, sizeof line, stdin)) {
        unsigned id;
        int rows;
        if (sscanf(line, "pod_history %u %d", &id, &rows) == 2) {
            if (!sim_history_read(stdin, id, rows)) return 1;
            continue;
        }
        if (!strncmp(line,"brand=",6)) {
            line[strcspn(line,"\r\n")]=0;
            pod_brand_set(line+6);
            continue;
        }
        if (!strcmp(line, "pod_rgb\n")) {
            if (fread(rgb, 1, sizeof rgb, stdin) != sizeof rgb) return 1;
            uint16_t *face = heap_caps_malloc(466*466*sizeof(*face), MALLOC_CAP_SPIRAM);
            if (!face) return 1;
            for (size_t i = 0; i < 466*466; ++i) {
                const unsigned char *p = rgb + 3*i;
                face[i] = ((p[0] & 248) << 8) | ((p[1] & 252) << 3) | (p[2] >> 3);
            }
            muse_ui_face_bg_set(face);
            continue;
        }
        char *key = trim(line), *value = strchr(key, '=');
        if (value) {
            *value++ = 0;
            if (!strcmp(key, "stroke") || !strcmp(key, "tap")) {
                stream_touch(value, !strcmp(key,"tap"));
                continue;
            }
            if (!apply_setting(key, value, false)) fprintf(stderr,"Invalid %s\n",key);
            continue;
        }
        render_for(40, false);
        SDL_Renderer *renderer = lv_sdl_window_get_renderer(sim_board_display());
        int w,h;
        if (!renderer || SDL_GetRendererOutputSize(renderer,&w,&h) || w!=466 || h!=466 ||
            SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_RGBA32,pixels,466*4)) return 1;
        if (getenv("POD_DIAL")) fprintf(frames,"%d %d ",pod_output_volume(),muse_settings_speaker_on());
        if (getenv("POD_HISTORY")) sim_history_state(frames);
        if (fwrite(pixels,1,sizeof pixels,frames)!=sizeof pixels || fflush(frames)) break;
    }
    return 0;
}
