#include <stdio.h>
#include <assert.h>
#include "pod_lua_vm.h"
static uint16_t frame[GAME_PX],pixels[ART_PX];
static uint8_t input[PACKAGE_MAX];
static uint8_t catalog[ILLUSTRATED_MAX];
static shop_job_t job;
/* Compare the scanline implementation against the definition by angle.
 * Points exactly on a boundary can round either way. */
static void check_sectors(void){
    const char *src="return function(e,t,x,y) sector(117,118,65,21,x,y,0xffffff) return '','','','','',0 end";
    pod_vm_t vm;
    pod_lua_view_t out;
    game_draw_t draw={.frame=frame,.art=pixels,.art_count=ART2_PX};
    assert(vm_open(&vm,src,strlen(src),&out,draw)==200);
    int widths[]={1,19,45,89,90,91,135,179,180};
    for(int a=-360;a<=360;a+=15)for(int w=0;w<9;w++){
        vm.draw.x=a;vm.draw.y=widths[w];
        assert(vm_frame(&vm,0,50,&out)==200);
        for(int y=-66;y<=66;y++)for(int x=-66;x<=66;x++){
            int d=x*x+y*y;
            double gap=fabs(remainder(atan2(x,-y)*57.295779513-a,360));
            if(fabs(gap-widths[w])<.02)continue;
            bool inside=d>44*44 && d<=65*65 && gap<=widths[w];
            assert((frame[(118+y)*234+117+x]==65535)==inside);
        }
    }
    vm_stop(&vm);
}
/* Replay inputs through the same sandbox and read public labels / RGB565.
 * Don't inject Lua globals or inspect private script variables. */
static void replay(const char *id,pod_vm_t *vm,pod_lua_view_t out){
    #define APP(name) (!strcmp(id,name))
    #define STEP(e,ms,u,v) do {vm->draw.x=(u);vm->draw.y=(v); \
        assert(vm_frame(vm,e,ms,&out)==200);} while(0)
    #define TAP(ms,u,v) STEP(4,ms,u,v)
    #define TICK(ms) STEP(0,ms,0,0)
    #define NOTE(s) (!strcmp(out.note,s))
    #define VALUE(s) (!strcmp(out.value,s))
    if(APP("reactor")){
        TAP(1,117,118); STEP(10,30,117,118);
        for(int i=1;i<=21;i++)TAP(50*i,117,118);
        assert(vm->draw.saved[1]==21 && vm->draw.saved[0]==21);
        TAP(1200,155,161);
        assert(vm->draw.saved[3]==1 && vm->draw.dirty);
        for(int i=1;i<=10;i++)TICK(1200+100*i);
        assert(vm->draw.saved[1]==2);
    }else if(APP("mine-ring")){
        TAP(0,117,118);STEP(10,50,117,118);
        TAP(100,117,59);STEP(9,650,117,59);STEP(10,700,117,59);
        assert(VALUE("0"));
        TAP(800,117,59);STEP(9,1400,117,59);STEP(10,1450,117,59);
        TAP(1550,117,59);STEP(10,1600,117,59);
        assert(atoi(out.value)>0);
    }else if(APP("pet-orb")){
        TAP(0,117,118);STEP(10,50,117,118);TAP(300,68,160);
        assert(vm->draw.saved[2]==92 && vm->draw.saved[5]==1);
    }else if(APP("gyro-maze")){
        TAP(0,117,118);TICK(50);
        uint16_t before=frame[181*234+117];
        vm->draw.ax=30;
        for(int i=2;i<=12;i++)TICK(i*50);
        assert(frame[181*234+117]!=before);
    }else if(APP("tris")){
        TAP(50,73,76);
        assert(frame[120*234+129]==0xfb31); /* CPU takes centre */
        TAP(110,117,76);
        assert(frame[76*234+173]==0xfb31); /* blocks top row */
    }else if(APP("riflessi")){
        TAP(500,117,120);assert(NOTE("Troppo presto!"));
        TAP(600,117,120);TICK(6000);assert(NOTE("Ora!"));
        TAP(6205,117,120);assert(NOTE("Tempo  /  205 ms"));
    }else if(APP("eco")){
        TICK(500);
        int x=0,y=0;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
            int u=117+i*18,v=120+j*24;
            if(frame[v*234+u]==65535){x=u;y=v;}
        }
        assert(x && y);
        TICK(970);TICK(1190);assert(NOTE("Ripeti la sequenza"));
        TAP(1200,117,120);assert(NOTE("Ripeti la sequenza"));
        TAP(1360,x,y);assert(NOTE("Osserva  /  2 di 24"));
    }else if(APP("labirinto")){
        int queue[81]={10},parent[81]={0},n=1;
        parent[10]=-1;
        for(int i=0;i<n;i++)for(int j=0;j<4;j++){
            int k=queue[i]+(int[]){1,-1,9,-9}[j];
            assert(k>=0 && k<81);
            if(parent[k] || frame[(68+k/9*14)*234+61+k%9*14]==0x83dd)continue;
            parent[k]=queue[i];queue[n++]=k;
        }
        assert(n==31 && parent[70]);
        int path[81],len=0;
        for(int k=70;k!=10;k=parent[k])path[len++]=k;
        int d=path[--len]-10;
        vm->draw.ax=d%9*20;vm->draw.ay=d/9*20;
        TICK(450);vm->draw.ax=vm->draw.ay=0;
        for(int i=len-1;i>=0;i--)TAP(500+(len-i)*60,61+path[i]%9*14,68+path[i]/9*14);
        assert(strstr(out.note,"Uscita"));
    }else if(APP("rimbalzo")){
        TAP(10,117,120);assert(NOTE("Tocca il bordo per servire"));
        STEP(5,20,141,69);
        for(int i=1;i<=12;i++)TICK(20+100*i);
        assert(VALUE("1/10"));
    }else if(APP("spilli")){
        TAP(0,117,120);assert(VALUE("1/8"));
        TAP(30,117,120);assert(VALUE("1/8"));
    }else if(APP("lucciole")){
        for(int k=0;k<12;k++){
            int x=0,y=0,count=0;
            for(int j=48;j<=140;j++)for(int i=20;i<214;i++){
                if(frame[j*234+i]==0xfe4a){x+=i;y+=j;count++;}
            }
            assert(count>30);
            TAP(k*300,x/count,y/count);
            TICK(k*300+100);TICK(k*300+200);
        }
        assert(VALUE("12/12") && strstr(out.note,"Vittoria"));
        TICK(3600);TICK(3650);TAP(3700,117,120);assert(VALUE("0/12"));
    }else if(APP("timer") || APP("cronometro")){
        STEP(1,100,0,0); STEP(1,1600,0,0); TICK(8000);
        assert(NOTE("In pausa") && !strcmp(out.left,"Riprendi"));
        assert(APP("timer")?VALUE("00:58.5"):VALUE("00:01.5"));
        STEP(1,9000,0,0);TICK(67500);
        if(APP("timer"))assert(VALUE("00:00.0") && vm->draw.action==CHIRP);
    }
    #undef APP
    #undef STEP
    #undef TAP
    #undef TICK
    #undef NOTE
    #undef VALUE
}
static void capture(const app_info_t *a,int tick){
    const char *path=getenv("POD_FRAMES");
    if(!path)return;
    char file[512];
    snprintf(file,sizeof file,"%s/%s-%d.raw",path,a->id,tick);
    FILE *f=fopen(file,"wb"); assert(f);
    assert(fwrite(frame,1,sizeof frame,f)==sizeof frame);
    fclose(f);
}
static void check_pages(const char *path){
    static shop_job_t page;
    char file[4096];
    const char *name=strrchr(path,'/');
    int prefix=name?(int)(name+1-path):0;
    for(int g=0;g<=6;g++){
        page.group=g;
        page.remote.count=0;
        int expected=0,source=0;
        for(int i=0;i<job.remote.count;i++)expected+=store_matches(&job.remote.items[i].info,g);
        do{
            int start=page.remote.count;
            snprintf(file,sizeof file,"%.*sp%d-%d.pod",prefix,path,g,start/PAGE_ROWS);
            FILE *f=fopen(file,"rb");assert(f);
            size_t n=fread(catalog,1,PAGE_MAX_BYTES,f);
            assert(fgetc(f)==EOF && n>=20);fclose(f);
            assert(store_page(&page,catalog,n-1)==422 && page.remote.count==start);
            if(start){
                catalog[12]^=1;
                assert(store_page(&page,catalog,n)==409 && page.remote.count==start);
                catalog[12]^=1;
            }
            assert(store_page(&page,catalog,n)==200 && page.total==expected);
            assert(page.loaded==(expected-start>10?start+10:expected));
            if(page.loaded)assert(store_page(&page,catalog,n)==422);
            for(int i=start;i<page.loaded;i++){
                while(!store_matches(&job.remote.items[source].info,g))source++;
                assert(!memcmp(&page.remote.items[i],&job.remote.items[source],sizeof(listing_t)));
                assert(!memcmp(page.covers[i],job.covers[source],ICON_PX*2));
                source++;
            }
        }while(page.loaded<expected);
    }
}
int main(int argc,char **argv){
    check_sectors();
    assert(argc>3 && argc<=CATALOG_MAX+3);
    for(int i=1;i<=2;i++){
        FILE *f=fopen(argv[i],"rb"); assert(f);
        size_t n=fread(catalog,1,sizeof catalog,f);
        assert(fgetc(f)==EOF);fclose(f);
        assert(n>8 && !store_catalog(&job,catalog,n-1));
        assert(store_catalog(&job,catalog,n) && job.remote.count==argc-3);
        for(int k=0;k<job.remote.count;k++)assert(job.illustrated[k]==(i==2));
        if(i==1)job.local=job.remote;
        else assert(!memcmp(&job.local,&job.remote,sizeof job.local));
    }
    check_pages(argv[2]);
    uint8_t invalid[]={0,0,1,1};
    assert(!store_cover(pixels,invalid,sizeof invalid,false));
    invalid[1]=9;
    assert(!store_cover(pixels,invalid,sizeof invalid,false));
    assert(store_cover(pixels,invalid,sizeof invalid,true));
    store_space(&job,true,4096*1024,732*1024);
    assert(job.space_known && job.free_kib==2852 && !store_used_kib(&job));
    job.app_bytes=1024;
    assert(store_used_kib(&job)==1);
    job.app_bytes+=sizeof(listing_t);
    assert(store_used_kib(&job)==2);
    store_space(&job,true,STORE_RESERVE_BYTES+1023,0);
    assert(job.space_known && !job.free_kib);
    store_space(&job,true,STORE_RESERVE_BYTES,1);
    assert(job.space_known && !job.free_kib);
    store_space(&job,true,32,33);
    assert(!job.space_known && !job.free_kib);
    store_space(&job,false,4096*1024,0);
    assert(!job.space_known && !job.free_kib);
    for(int k=3;k<argc;k++){
        FILE *f=fopen(argv[k],"rb"); assert(f);
        unsigned len=fread(input,1,sizeof input,f);
        fclose(f);
        app_info_t *a=(app_info_t *)input;
        assert(app_ok(a)&&len==a->size&&app_unpack(a,pixels));
        assert(!memcmp(a,&job.remote.items[k-3].info,sizeof *a));
        assert(!memcmp(pixels,job.covers[k-3],ICON_PX*2));
        size_t bytes=a->size-sizeof(*a)-a->code;
        uint16_t offline[ICON_PX];
        assert(store_cover(offline,input+sizeof(*a)+a->code,bytes>COVER_MAX?COVER_MAX:bytes,true));
        assert(!memcmp(offline,pixels,sizeof offline));
        pod_vm_t vm;
        pod_lua_view_t out;
        bool game=a->category && strcmp(a->id,"ritmo");
        game_draw_t draw={.frame=game?frame:NULL,.art=pixels,.art_count=a->art,.random=59,.volume=50,
            .clock=!strcmp(a->id,"timer") || !strcmp(a->id,"cronometro")};
        printf("%s ",a->id);fflush(stdout);
        int rc=vm_open(&vm,(char *)(a+1),a->code,&out,draw);
        if(game && rc==200)capture(a,0);
        bool next=a->art==ART2_PX;
        if(next && rc==200)rc=vm_frame(&vm,4,0,&out);
        for(int i=1;i<=(next?900:180) && rc==200;i++){
            vm.draw.x=35+rand()%165;vm.draw.y=55+rand()%124;
            vm.draw.ax=rand()%90-45;vm.draw.ay=rand()%90-45;
            int event=next?(int[]){4,5,5,0,0,i%3?0:9,10,0,0,0}[i%10]:(i%7?0:(game?4:1+i%2));
            rc=vm_frame(&vm,event,i*50,&out);
            if(game && i==15)capture(a,i);
        }
        if(rc!=200){fprintf(stderr,"error %d %s\n",rc,lua_tostring(vm.state,-1));return 1;}
        vm_stop(&vm);
        assert(!vm.used);
        assert(vm_open(&vm,(char *)(a+1),a->code,&out,draw)==200);
        replay(a->id,&vm,out);
        vm_stop(&vm);
        assert(!vm.used);
    }
    puts("OK");
}
