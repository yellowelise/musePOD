/* Local OpenRouter turns. The JPEG follows the two strings in the same
 * atomic file. Text-only turns never evict a saved image. */
#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#ifndef POD_ARCHIVE_DIR
#define POD_ARCHIVE_DIR "/files/.pod-chat"
#endif
#define POD_IMAGES 4
#define POD_SLOTS (POD_SAVED_ROWS / 2)
#define POD_JPEG_MAX (576u * 1024u)
typedef struct {
    uint32_t magic, owner, id, jpeg;
    int64_t at;
    uint16_t q, a;
    char provider[48];
} saved_header_t;
typedef struct { saved_header_t h; int slot; } saved_slot_t;

static void saved_path(char path[128], int slot)
{
    snprintf(path,128,POD_ARCHIVE_DIR "/turn-%02d",slot);
}

static bool saved_header(FILE *f, uint32_t owner, saved_header_t *h)
{
    return owner && fread(h,1,sizeof *h,f)==sizeof *h && h->magic==0x504f4401 &&
        h->owner==owner && h->id && h->q<4096 && h->a<4096 &&
        h->jpeg<=POD_JPEG_MAX && h->provider[0] && !h->provider[sizeof h->provider-1];
}

static int saved_index(uint32_t owner,saved_slot_t *list)
{
    int n=0;
    for(int i=0;i<POD_SLOTS;i++){
        char path[128];
        saved_path(path,i);
        FILE *f=fopen(path,"rb");
        if(!f)continue;
        saved_slot_t item={.slot=i};
        bool valid=saved_header(f,owner,&item.h);
        fclose(f);
        if(!valid)continue;
        int j=n++;
        while(j && list[j-1].h.id<item.h.id){list[j]=list[j-1];j--;}
        list[j]=item;
    }
    return n;
}

static size_t saved_len(const char *text)
{
    size_t n=strnlen(text,4096);
    if(n==4096){
        n=4095;
        while(n && ((unsigned char)text[n]&0xc0)==0x80)n--;
    }
    return n;
}

static uint32_t saved_write(uint32_t owner,int64_t at,const char *provider,const char *question,
                            const char *answer,const void *jpeg,size_t bytes)
{
    if(!owner || bytes>POD_JPEG_MAX || (bytes && !jpeg))return 0;
    saved_slot_t list[POD_SLOTS];
    int n=saved_index(owner,list),slot=-1;
    int begin=bytes?0:POD_IMAGES,end=bytes?POD_IMAGES:POD_SLOTS;
    bool used[POD_SLOTS]={0};
    for(int i=0;i<n;i++){
        used[list[i].slot]=true;
        if(list[i].slot>=begin && list[i].slot<end)slot=list[i].slot;
    }
    for(int i=begin;i<end;i++)if(!used[i]){slot=i;break;}
    saved_header_t h={.magic=0x504f4401,.id=n?list[0].h.id+1:1,.at=at,.owner=owner,
                      .jpeg=bytes,.q=saved_len(question),.a=saved_len(answer)};
    snprintf(h.provider,sizeof h.provider,"%s",provider);
    if(!h.id || slot<0)return 0;
    mkdir(POD_ARCHIVE_DIR,0700);
    const char *tmp=POD_ARCHIVE_DIR "/pending";
    FILE *f=fopen(tmp,"wb");
    if(!f)return 0;
    bool ok=fwrite(&h,1,sizeof h,f)==sizeof h && fwrite(question,1,h.q,f)==h.q &&
            fwrite(answer,1,h.a,f)==h.a && (!bytes || fwrite(jpeg,1,bytes,f)==bytes);
    if(fclose(f)!=0)ok=false;
    char path[128];
    saved_path(path,slot);
    if(ok && rename(tmp,path)==0)return h.id;
    unlink(tmp);
    return 0;
}

static int saved_read(uint32_t owner,pod_message_t *rows)
{
    saved_slot_t list[POD_SLOTS];
    int n=saved_index(owner,list),count=0;
    for(int i=0;i<n;i++){
        char path[128];
        saved_path(path,list[i].slot);
        FILE *f=fopen(path,"rb");
        if(!f)continue;
        saved_header_t h;
        pod_message_t *a=&rows[count],*q=a+1;
        bool ok=saved_header(f,owner,&h) && h.id==list[i].h.id &&
            fread(q->text,1,h.q,f)==h.q && fread(a->text,1,h.a,f)==h.a;
        fclose(f);
        if(!ok)continue;
        q->text[h.q]=a->text[h.a]=0;
        q->user=true;a->user=false;
        a->at=q->at=h.at;
        a->picture=h.jpeg?h.id:0;q->picture=0;
        strcpy(a->provider,h.provider);strcpy(q->provider,h.provider);
        count+=2;
    }
    return count;
}

static FILE *saved_jpeg(uint32_t owner,uint32_t id,size_t *bytes)
{
    for(int i=0;i<POD_IMAGES;i++){
        char path[128];
        saved_path(path,i);
        FILE *f=fopen(path,"rb");
        if(!f)continue;
        saved_header_t h;
        if(saved_header(f,owner,&h) && h.id==id && h.jpeg && !fseek(f,h.q+h.a,SEEK_CUR)){
            *bytes=h.jpeg;
            return f;
        }
        fclose(f);
    }
    return NULL;
}
