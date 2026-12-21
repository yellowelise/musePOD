#include <assert.h>
#define POD_MESSAGES_ONLY
#define POD_ARCHIVE_DIR "test-chat"
#include "pod_history_page.h"
#include "pod_archive.h"

int main(void)
{
    const unsigned char jpeg[]={255,216,0,128,255,217};
    pod_message_t rows[POD_SAVED_ROWS]={0};
    for(unsigned i=1;i<=5;i++)
        assert(saved_write(12,i,"FLUX","prompt","Foto",jpeg,sizeof jpeg)==i);
    char text[4200];
    memset(text,'x',4094);
    strcpy(text+4094,"è lungo");
    for(unsigned i=6;i<=17;i++)
        assert(saved_write(12,i,"Google","domanda",text,NULL,0)==i);
    assert(!saved_read(13,rows));
    assert(saved_read(12,rows)==28);
    assert(rows[0].at==17 && rows[19].at==8 && rows[20].picture==5 && rows[26].picture==2);
    assert(strlen(rows[0].text)==4094 && rows[1].user && !strcmp(rows[1].provider,"Google"));
    size_t size=0;
    assert(!saved_jpeg(13,5,&size) && !saved_jpeg(12,1,&size));
    FILE *f=saved_jpeg(12,5,&size);
    unsigned char buf[sizeof jpeg];
    assert(f && size==sizeof buf && fread(buf,1,size,f)==size && !memcmp(buf,jpeg,size));
    fclose(f);
    assert(!saved_write(12,18,"FLUX","prompt","Foto",jpeg,POD_JPEG_MAX+1));
    assert(access(POD_ARCHIVE_DIR "/pending",F_OK)!=0);
    puts("POD archive passed");
}
