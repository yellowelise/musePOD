#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#define CATALOG_MAX 64
#define ICON_PX (76*27)
#define GAME_PX (234*234)
#define ART_PX (ICON_PX+GAME_PX+2*44*40)
#define PACKAGE_MAX (128*1024)
#define SOURCE_MAX 32768
#define ART2_PX (ICON_PX+GAME_PX+8*16*16)
#define CATALOG_MAGIC "PODCAT01"
#define ILLUSTRATED_MAGIC "PODCAT02"
#define COVER_MAX (ICON_PX*4u)
#define ILLUSTRATED_MAX (8+CATALOG_MAX*(sizeof(listing_t)+4+COVER_MAX))
#ifdef POD_SIM_STORE
#define STORE_FOLDER ".podstore"
#else
#define STORE_FOLDER "/files/.podstore"
#endif
#define STORE_RESERVE_BYTES (512u*1024u)
typedef struct {
    char id[16],title[24],summary[64];
    uint32_t version,category,size,code,art;
} app_info_t;
typedef struct {app_info_t info;uint8_t digest[32];} listing_t;
_Static_assert(sizeof(listing_t)==156,"store format v1");
typedef struct {
    int count;
    listing_t items[CATALOG_MAX];
} inventory_t;
#define PAGE_ROWS 10
#define PAGE_MAX_BYTES (20+PAGE_ROWS*(sizeof(listing_t)+4+COVER_MAX))
enum { STORE_SCAN=1,STORE_FETCH,STORE_ADD,STORE_REMOVE,STORE_MORE };
typedef struct {
    inventory_t local,remote;
    listing_t choice;
    int op,code,group,total,loaded;
    uint8_t revision[8],indices[CATALOG_MAX];
    unsigned app_bytes,free_kib;
    bool space_known;
    unsigned owner;
    /* Only the visible catalog needs covers. This job is allocated in PSRAM. */
    uint16_t covers[CATALOG_MAX][ICON_PX];
    bool illustrated[CATALOG_MAX];
    bool browsing;
} shop_job_t;
static inline unsigned store_used_kib(const shop_job_t *j)
{
    return (j->app_bytes+1023u)/1024u;
}
static inline void store_space(shop_job_t *j,bool valid,size_t total,size_t used)
{
    j->space_known=valid && used<=total;
    j->free_kib=0;
    if(j->space_known && total-used>STORE_RESERVE_BYTES)
        j->free_kib=(total-used-STORE_RESERVE_BYTES)/1024u;
}
static inline bool app_ok(const app_info_t *a)
{
    size_t n=strnlen(a->id,sizeof a->id);
    if(!n || n>=sizeof a->id || strspn(a->id,"abcdefghijklmnopqrstuvwxyz0123456789-")!=n ||
       !strncmp(a->id,"usb-",4) || !a->version || a->version>9999 || a->category>4 ||
       a->size>PACKAGE_MAX || !a->code || a->code>SOURCE_MAX || a->size<=sizeof(*a)+a->code ||
       (a->art!=ICON_PX && a->art!=ART_PX && a->art!=ART2_PX))return false;
    const char *fields[]={a->title,a->summary};
    for(int k=0;k<2;k++){
        size_t cap=k?64:24;
        if(!*fields[k] || !memchr(fields[k],0,cap))return false;
        for(const char *s=fields[k];*s;s++)if(*s<32 || *s>126)return false;
    }
    return true;
}
static inline bool app_unpack(const app_info_t *a,uint16_t *pixels)
{
    const uint8_t *p=(const uint8_t *)(a+1)+a->code;
    size_t used=0,bytes=a->size-sizeof(*a)-a->code;
    if(bytes%4)return false;
    for(size_t i=0;i<bytes;i+=4){
        unsigned n=p[i]+256u*p[i+1],word=p[i+2]+256u*p[i+3];
        if(!n || n>a->art-used)return false;
        if(pixels)for(unsigned j=0;j<n;j++)pixels[used+j]=word;
        used+=n;
    }
    return used==a->art;
}
static inline int app_find(const inventory_t *inv,const char *id)
{
    for(int i=0;i<inv->count;i++)if(!strcmp(inv->items[i].info.id,id))return i;
    return -1;
}
/* The last run in a package may continue into the game's background. */
static inline bool store_cover(uint16_t *out,const uint8_t *p,size_t bytes,bool package)
{
    unsigned used=0;
    if(bytes%4 || bytes>COVER_MAX)return false;
    for(size_t i=0;i<bytes;i+=4){
        unsigned n=p[i]+256u*p[i+1],word=p[i+2]+256u*p[i+3];
        if(!n || (!package && n>ICON_PX-used))return false;
        if(n>ICON_PX-used)n=ICON_PX-used;
        for(unsigned k=0;k<n;k++)out[used++]=word;
        if(used==ICON_PX)return package || i+4==bytes;
    }
    return false;
}
static inline bool store_matches(const app_info_t *a,int group)
{
    return !group || (group==6?a->art==ART2_PX:a->category+1==group);
}
static inline bool store_records(shop_job_t *j,const uint8_t *data,size_t bytes,bool art,int limit)
{
    inventory_t *inv=&j->remote;
    while(bytes){
        int k=inv->count;
        if(k>=limit || bytes<sizeof(listing_t))return false;
        listing_t *row=&inv->items[k];
        memcpy(row,data,sizeof *row);
        data+=sizeof *row;bytes-=sizeof *row;
        if(!app_ok(&row->info) || !store_matches(&row->info,j->group) || app_find(inv,row->info.id)>=0)return false;
        if(art){
            if(bytes<4)return false;
            uint32_t len;
            memcpy(&len,data,4);data+=4;bytes-=4;
            if(len>bytes || !store_cover(j->covers[k],data,len,false))return false;
            data+=len;bytes-=len;
        }
        j->illustrated[k]=art;
        inv->count++;
    }
    return inv->count>0;
}
static inline bool store_catalog(shop_job_t *j,const uint8_t *data,size_t bytes)
{
    if(bytes<8)return false;
    bool art=!memcmp(data,ILLUSTRATED_MAGIC,8);
    if(!art && memcmp(data,CATALOG_MAGIC,8))return false;
    j->remote.count=0;
    return store_records(j,data+8,bytes-8,art,CATALOG_MAX);
}
/* Publish a batch only once its complete sequence and all covers are valid. */
static inline int store_page(shop_job_t *j,const uint8_t *data,size_t bytes)
{
    int start=j->remote.count;
    if(bytes<20 || memcmp(data,"PODPAGE1",8) || data[8]!=j->group || data[9]!=start ||
       data[10]>CATALOG_MAX || start%PAGE_ROWS)return 422;
    int total=data[10],count=data[11];
    if(start && (total!=j->total || memcmp(data+12,j->revision,8)))return 409;
    if(start>total || count!=(total-start>PAGE_ROWS?PAGE_ROWS:total-start))return 422;
    if((count?!store_records(j,data+20,bytes-20,true,start+count):bytes!=20) ||
       j->remote.count!=start+count){
        j->remote.count=start;
        return 422;
    }
    memcpy(j->revision,data+12,8);
    j->total=total;
    j->loaded=j->remote.count;
    return 200;
}
bool store_start(shop_job_t *j);
bool store_ready(void);
