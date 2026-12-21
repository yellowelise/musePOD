"""Offline test of the actual ESP request builders with a host base64 encoder."""
from pathlib import Path
import base64
import io
import json
import subprocess
import tempfile
import wave

src=Path(__file__).with_name('pod_direct.c').read_text()
lib=Path.home()/'musepod/sdk/esp32/managed_components/espressif__cjson/cJSON'
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['cc','-Wall','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all',
                    Path(__file__).with_name('test-tone.c'),'-lm','-o',Path(d)/'tone'],check=True)
    subprocess.run([Path(d)/'tone'],check=True)
    unit=Path(d)/'body.c'
    exe=Path(d)/'test'
    unit.write_text('''
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>
#include "cJSON.h"
#define heap_caps_realloc(p,n,c) realloc(p,n)
#define heap_caps_malloc(n,c) malloc(n)
static int mbedtls_base64_encode(unsigned char *dst,size_t cap,size_t *out,const unsigned char *src,size_t len) {
    if(cap<=4*((len+2)/3))return -1;
    *out=EVP_EncodeBlock(dst,src,len);
    return 0;
}
''' + src[src.index('typedef struct {'):src.index('static const model_t models')] +
        src[src.index('typedef enum { PROVISION'):src.index('} job_t;')+len('} job_t;')] +
        src[src.index('static char *audio_body'):src.index('/* The S3 ROM decoder')] + '''
int main(void){
    for(int i=0;i<2;++i){
        model_t m={.audio=i==0,.id="test/model",.prompt="Test"};
        job_t job={.input=calloc(1,480000),.len=480000};
        char *data=audio_body(&m,&job);
        puts(data);
        free(data);
        m.image=i==1;
        data=text_body(&m,"A \\"test\\"");
        puts(data);
        cJSON_free(data);
    }
}
''')
    subprocess.run(['cc','-I'+str(lib),unit,lib/'cJSON.c','-lcrypto','-lm','-o',exe],check=True)
    voice,text,stt,img=map(json.loads,subprocess.check_output([exe]).splitlines())
    assert text['messages'][1]['content']==img['prompt']
    assert img['output_format']=='jpeg'
    assert stt['model']=='openai/whisper-1'
    for audio in [voice['messages'][0]['content'][1],stt]:
        with wave.open(io.BytesIO(base64.b64decode(audio['input_audio']['data'],validate=True))) as f:
            assert (f.getframerate(),f.getsampwidth(),f.getnchannels(),f.getnframes())==(16000,2,1,240000)
    print('Direct text, image, audio and 15 second WAV transcription payloads OK')
