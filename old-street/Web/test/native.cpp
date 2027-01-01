// CPU only: generate a native reference for the WebAssembly boundary.
#include "../engine/bridge.cpp"
#include <cassert>
int main(){
    boot();options(1280,720,1,4,0,0,0);
    printf("mode,step,x,y,z,size,body,meals,fractures,buildings,exit,stage,carvings,moving,view,draws\n");
    for(int m:{0,12,8,100,109}){
        if(!startGame(m,0,-1,7))return 2;
        int until=m?480:1520;
        for(int t=0;t<=until;t+=40){
            if(t)advance(40,0,1,0,0,1,t==40?1:0);
            prepare();auto s=live();
            printf("%d,%d,%.7g,%.7g,%.7g,%.7g,%.0f,%.0f,%.0f,%.0f,%.7g,%.0f,%d,%d,%d,%d\n",
                 m,t,s[4],s[5],s[6],s[1],s[8],s[2],s[10],s[11],s[20],s[24],packet[31],packet[32],draw->passes[8].count,packet[19]);
            assert(std::isfinite(s[1])&&s[1]>0&&draw->passes[8].count>0);
            if(!m&&t==800){auto n=storeGame();assert(n&&restoreGame());}
        }
    }
    for(int m=1;m<=12;m++)assert(startGame(m,0,-1,7));
    for(int m=0;m<10;m++){assert(startGame(101,m,-1,22));prepare();}
    fprintf(stderr,"native ready, %d vertices, %d indices, %d meshes, %d bytes/frame\n",
            packet[1],packet[3],packet[5],packet[7]);
}
