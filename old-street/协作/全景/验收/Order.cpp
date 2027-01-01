#include "Pilot.hpp"
#include <memory>
using namespace run;
// Use the normal movement path from a new ticket, not touch()/eat().
// Release the jaw between courses, so a nearby fourth item cannot steal one.
static bool order(const Scene& scene,int n,int who,uint32_t seed,bool slow,int quiet=0){
    auto game=std::make_unique<Game>(scene);
    Game& g=*game;auto& t=g.circuit;
    t.open(g,{n,who,R::Route,seed});
    const auto& st=t.stops[n];
    auto recipe=line::dish(n);
    P steps[]={recipe.a,recipe.b,recipe.c};
    int k=0,rest=0,wrong=-1,held=0;
    int ticks=slow?8:4;
    for(int time=0;time<1200&&k<3;time+=ticks){
        int index=st.first+1+k;
        const auto& b=t.props[index];
        assert(b.part==steps[k]);
        V target=b.closest(g.mouth());V delta=xy(target-g.p);
        float distance=len(delta);
        Input pad=steer(g,target,clamp(distance*2.4f,.19f,.94f));
        if(t.candidate==index){
            pad.x=pad.y=0;
            if(rest<=0){pad.bite=true;held++;}
        }else if(dotp(heading(g.yaw),unit(delta))<.39f&&distance<.35f){
            pad.x*=.41f;pad.y*=.41f;
        }
        if(rest>0)rest-=ticks;
        int meals=t.count;
        press(g,pad,ticks);
        if(meals!=t.count){
            if(t.lastFood!=int(steps[k])){wrong=t.lastFood;break;}
            ++k;rest=slow?31:17;
        }
    }
    bool ok=(t.dishes&(1u<<n))&&k==3&&t.count==3&&t.best>=3&&g.has(recipe.gift);
    if(!ok&&!quiet)printf("miss stop=%d who=%d seed=%u slow=%d ate=%d wrong=%d time=%.3f best=%d target=%d held=%d loc=(%.2f,%.2f) range=%.2f\n",
                 n,who,seed,int(slow),k,wrong,t.elapsed,t.best,t.candidate-st.first,held,g.p.x,g.p.y-line::start(n),
                 len(xy(t.props[st.first+1+std::min(k,2)].at-g.p)));
    return ok;
}
int main(){
    auto world=std::make_unique<Scene>();world->build();
    int made=0,total=0;
    for(int i=0;i<line::courseRecipes;i++){
        int branch=0;
        for(int b:{-1,0})for(int slow=0;slow<2;slow++)for(int k=0;k<9;k++){
            bool ok=order(*world,i,b,1+unsigned(k*92821),slow,k>0);
            ++total;made+=ok;branch+=ok;
        }
        printf("ticket %02d | %s | orders=%d/36\n",i+1,line::dish(i).name,branch);
    }
    printf("Menu delivered=%d/%d via steering and bite in %lld ticks\n",made,total,frames);
    return made==total?0:1;
}

