/* Build-time exporter of the original arcade artwork. No game-specific images in flash. */
#include <stdio.h>
#include "pod_sprites.h"
#include "tools_art.h"
static pixel_field_t canvas;
#include "boards.h"
int main(void){
    for(int id=TRIS;id<=POD_TOWER;id++){
        if(id>=TOOLS && id<=CHANNEL)continue;
        memset(canvas,0,sizeof canvas);
        if(id>=POD_FOX) {
            px_landscape(canvas,id);
            for(int y=0;y<27;y++)for(int x=0;x<76;x++)canvas[y][x]=canvas[52+5*y][3*x];
            px_actor(canvas,id,38,14,1,0);
        } else if(id>=POD_RINGS)cover_puzzle(canvas,id);
        else if(id>=POD_ORBIT)cover_action(canvas,id);
        else cover_classic(canvas,id);
        for(int y=0;y<27;y++)fwrite(canvas[y],2,76,stdout);
        if(id>=POD_FOX){
            px_landscape(canvas,id);
            fwrite(canvas,1,sizeof canvas,stdout);
            for(int k=0;k<2;k++){
                memset(canvas,0,sizeof canvas);
                /* The ship and the idol shrink near impact or the top of the tower. */
                int small=k && (id==POD_SPACE || id==POD_TOWER);
                px_actor(canvas,id,22,20,small?1:2,k);
                for(int y=0;y<40;y++)fwrite(canvas[y],2,44,stdout);
            }
        } else {
            board(id);
            fwrite(canvas,1,sizeof canvas,stdout);
            for(int k=0;k<2;k++){
                memset(canvas,0,sizeof canvas);
                tile(id,k);
                for(int y=0;y<40;y++)fwrite(canvas[y],2,44,stdout);
            }
        }
    }
    for(int i=0;i<8;i++){
        tool_cover(canvas,i);
        for(int y=0;y<27;y++)fwrite(canvas[y],2,76,stdout);
    }
}
