/* Host test for the portrait mask and the fast, partially visible swipe path. */
#include <assert.h>
#include <stdio.h>
#include "muse_avatar_render.h"
/* Only the event fields used by the tileview callback. */
typedef struct { int duration; } lv_anim_t;
typedef struct { void *target; int code; void *param; } lv_event_t;
static int tile, canvas, invalidations;
static int *s_tv=&tile, *s_canvas=&canvas;
enum { LV_EVENT_SCROLL_BEGIN, LV_EVENT_SCROLL_END };
#define lv_event_get_target(e) ((e)->target)
#define lv_event_get_code(e) ((e)->code)
#define lv_event_get_param(e) ((e)->param)
#define lv_anim_set_duration(a,n) ((a)->duration=(n))
#define lv_obj_invalidate(obj) (++invalidations)
#define ESP_LOGI(...) ((void)0)
#define esp_timer_get_time() 1000000
#include "pod_avatar.h"

static uint16_t src[466 * 466], frame[512 * 512], strip[512 + 2];

static void check_scroll(void)
{
    lv_anim_t snap={400};
    lv_event_t drag={s_tv, LV_EVENT_SCROLL_BEGIN, NULL};
    lv_event_t begin={s_tv, LV_EVENT_SCROLL_BEGIN, &snap};
    lv_event_t release={s_tv, LV_EVENT_SCROLL_END, &tile};
    lv_event_t end={s_tv, LV_EVENT_SCROLL_END, NULL};
    pod_avatar_scroll(&drag);
    assert(atomic_load(&pod_avatar_scrolling));
    pod_avatar_scroll(&begin);
    pod_avatar_scroll(&release);
    assert(snap.duration==145 && atomic_load(&pod_avatar_scrolling) && invalidations==0);
    pod_avatar_scroll(&end);
    assert(!atomic_load(&pod_avatar_scrolling) && invalidations==1);
    pod_avatar_scroll(&drag);
    pod_avatar_scroll(&release);
    assert(!atomic_load(&pod_avatar_scrolling) && invalidations==2);
}

static void check_video(const muse_avatar_transform_t *pose)
{
    const muse_avatar_pixels_t image = {src, 192, 192};
    for (int i=0; i<192*192; ++i) src[i] = (uint16_t)(i*1327u);
    assert(muse_avatar_blit_transform(&image,320,pose,0,frame,320,0,319,0,319));
    for (int y=0; y<320; ++y) {
        int first = y % 17, last = 319-y%19;
        strip[0] = strip[last-first+2] = 0x1234;
        pod_video_row(src,y,first,last,strip+1);
        assert(strip[0]==0x1234 && strip[last-first+2]==0x1234);
        for (int x=first; x<=last; ++x) {
            uint16_t a=strip[x-first+1], b=frame[y*320+x];
            /* Averaging columns first can round a channel one step differently. */
            for (int shift=0; shift<=11; shift+=shift==0 ? 5 : 6) {
                int mask=shift==5 ? 63 : 31;
                int d=((a>>shift)&mask)-((b>>shift)&mask);
                assert(d>=-1 && d<=1);
            }
        }
    }
}

int main(void)
{
    const int edges[] = {1, 17, 162, 240, 319, 320, 350, 466, 512};
    muse_avatar_transform_t pose = {1000, 1000, 0, MUSE_AVATAR_FAST_SMOOTH};
    check_scroll();
    check_video(&pose);
    memset(src, 255, sizeof(src));
    for (int moving = 0; moving < 2; moving++) {
        atomic_store(&pod_avatar_scrolling, moving);
        for (size_t i = 0; i < sizeof(edges)/sizeof(edges[0]); ++i) {
            int n = edges[i];
            int dim = (i&1) ? 192 : 466;
            muse_avatar_pixels_t image = {src, dim, dim};
            assert(pod_avatar_blit(&image,n,&pose,0,frame,n,0,n-1,0,n-1));
            if (n > 1) {
                assert(!frame[0] && !frame[n*n-1]);
                assert(frame[(n/2)*n+n/2] == 0xffff);
            }
            for (int y=0; y<n; ++y) {
                int first=(y*17)%n, last=first+(y*23)%(n-first);
                strip[0] = strip[last-first+2] = 0x1234;
                assert(pod_avatar_blit(&image,n,&pose,0,strip+1,last-first+1,first,last,y,y));
                assert(strip[0]==0x1234 && strip[last-first+2]==0x1234);
                assert(!memcmp(strip+1,frame+y*n+first,(last-first+1)*sizeof(*strip)));
                for(int x=0;x<n;x++) assert(frame[y*n+x]==frame[y*n+n-1-x]);
            }
        }
    }
    puts("POD avatar: round mask, clipped strips and swipe path OK");
    return 0;
}
