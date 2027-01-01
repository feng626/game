#include "Detour.hpp"
#include "../Game/Snapshot.hpp"
#include <cassert>
#include <fstream>
using namespace alley;
static void upgrade(const Scene& s){
    int n=0;
    for(int t=0;t<=190;t++){
        if(t>16&&t%10)continue;
        std::ifstream io(".work/save3/"+std::to_string(t)+".sav",std::ios::binary);if(!io)continue;
        std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(io),{});
        Game g(s);
        assert(resume(g,bytes));n++;
        assert(fabsf(g.time-t)<.054f&&!g.miniatures());
        if(t==190)assert(g.completed()&&g.formCount()==38&&g.swallowed==521);
        auto copy=snapshot(g);assert(resume(g,copy));
    }
    if(n)printf("Pass: %d different saves from 3.0, including new and finished runs.\n",n);
}
int main(){
    Scene s;s.build();upgrade(s);
    int stages=0;
    for(int i=0;i<dominoCount;i++){
        Game g(s);g.domino(i);
        for(int k=0;k<6*120;k++)g.tickYard(stepTime),g.time+=stepTime;
        assert(g.parade());
        for(auto a:g.yard.swing)assert(std::abs(a)>1.1f);
    }
    printf("Pass: all %d domino starts ring the gong.\n",dominoCount);
    for(int r=0;r<4;r++){
        Detour drive;drive.scenic=r%2==0;drive.route=r;
        Game g(s),restore(s);int phase=-1,samples=0;float progress=0;
        for(int step=0;step<120*360;step++){
            Input a=drive.input(g);
            if(drive.phase!=phase||step%600==0){
                if(drive.phase!=phase)progress=g.time;
                phase=drive.phase;
                if(phase<19||step%2400==0)printf("Detour %d step %2d t%6.2f at %+.3f,%+.3f -> %+.2f,%+.2f %s %s size %.3f H%d D%d T%d\n",
                    r,phase,g.time,g.p.x,g.p.y,drive.point.x,drive.point.y,power(g.body).name,g.objective(),g.size,g.yard.lost,g.yard.activated,g.miniatures());
            }
            if(g.time-progress>17&&phase<19){fprintf(stderr,"stuck on detour %d step %d\n",r,phase);return 2;}
            g.step(a);g.cues.clear();
            if(g.completed())break;
            if(phase<19&&step%19==0){
                auto b=snapshot(g);assert(resume(restore,b));
                assert(snapshot(restore)==b&&g.yard.lost==restore.yard.lost);
                samples++;
            }
        }
        assert(g.completed()&&g.parade()&&g.miniatures()>=10&&g.has(Body::LionTrain));
        printf("Detour %d pass %.2fs at whale, %d miniature toys, %d saves, %d objects, %d forms.\n",r,g.time,g.miniatures(),samples,g.swallowed,g.formCount());stages++;
    }
    printf("Pass: %d/4 courtyard expeditions\n",stages);
}
