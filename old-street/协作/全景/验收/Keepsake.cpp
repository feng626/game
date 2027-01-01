#include "ToyRoute.hpp"
#include <memory>
using namespace run;
int main(int argc,char**){
    auto world=std::make_unique<Scene>();world->build();
    for(R rule:{R::Route,R::Remix,R::Light,R::Open}){
        auto sim=std::make_unique<Game>(*world);
        auto& g=*sim;auto& t=g.circuit;
        t.open(g,{line::Toys,-1,rule,971});
        auto& h=t.stops[t.area].hook;
        const auto& chair=t.props[h[7]];
        const auto& racer=t.props[h[8]];
        const auto& bird=t.props[h[8]+1];
        require(chair.available()&&racer.has(line::Stowed)&&bird.has(line::Stowed),"contents hidden");
        require(racer.parent==h[7]&&bird.parent==h[8],"two compartments");
        ToyRoute path;
        for(int i=0;i<1380&&path.collected<0;i++){
            auto pad=path.drive(g,i);
            press(g,pad,1,16);
            if(argc>1&&i%44==0)printf("%d.%d g %.2f %.2f %.2f, seat hp %d, car %.2f %.2f hp=%d pin %.2f %.2f %.2f, aim %d\n",
                path.stop,i,g.p.x,g.p.y-line::start(t.area),g.size,chair.hp,
                racer.at.x,racer.at.y-line::start(t.area),racer.hp,
                bird.at.x,bird.at.y-line::start(t.area),bird.at.z,t.candidate);
        }
        printf("%s seat=%d car %.2f m/s trunk=%d swallow=%d count=%d secret=%d\n",
               line::title(rule),path.seatAt,path.speed,path.tailAt,path.collected,t.count,t.secret);
        require(path.seatAt>=0&&path.speed>2.f&&chair.has(line::Shoved),"seat releases spring");
        require(path.tailAt>path.seatAt&&racer.has(line::Shoved),"car opens second");
        require(path.collected>path.tailAt&&t.taste[int(P::SwiftPin)]&&t.secret>=1,"catch the badge");
        passes::Record shelf;shelf.see(g,false);
        for(P food:{P::Sofa,P::SwiftPin}){
            int key=passes::shops+int(food);
            require(shelf.station(key)==line::Toys,"item points back to toy shop");
        }
        int key=passes::shops+int(P::SwiftPin);
        require(shelf.valid()&&shelf.owns(key)&&shelf.rareItem(key),"keepsake in album");
    }
    return summary();
}
