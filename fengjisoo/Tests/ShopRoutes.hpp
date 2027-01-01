#pragma once
#include "Rides.hpp"

namespace alley {
// A normal new game. Exercise both paths off the gallery, the independent
// delivery door and the collectable cabinet, without using challenge presets.
struct ShopRoutes {
    enum Path { Projector,Window,Knobs,SideBite,SideCharge,FastWindow,CrackFloor,PathCount };
    Path path=Projector;
    Rides guide;
    Walkthrough entry;
    bool marked=false,reached=false,special=false;
    int lastPin=-1;
    float rest=-1.f;
    Input input(Game& g){
        auto follow=[&](int id,bool bite=true){
            if(id!=lastPin){
                if(g.canPinRoom(id)&&g.paper.pin!=id)g.pinRoom(id);
                lastPin=id;
            }
            auto badge=g.paper.pin==id?g.paper.waypoint:g.nextRoom(id);
            if(!badge.valid)badge=g.roomPlace(id);
            return guide.chase.drive(g,badge.point,.972f,.889f,bite);
        };
        if(g.radioBox.escaped<0||g.points<4)return entry.input(g);
        if(path==SideBite||path==SideCharge){
            if(!g.unlockedSide())return entry.input(g);
            if(!reached){
                V to=v(wicket::center,-1.22f);
                if(len(xy(g.p-to))<.128f)reached=true;
                return guide.chase.drive(g,to,.88f,.79f,false);
            }
            Input pad=guide.chase.drive(g,v(g.inset.markX,1.436f),1,.721f,path==SideBite);
            pad.sprint=path==SideCharge;
            return pad;
        }
        if(path==Knobs){
            if(!g.roomDone(plan::Shell))return follow(plan::Shell);
            if(g.time-g.radioBox.detached<.692f)return {};
            if(!g.roomDone(plan::Drawer)){
                auto pad=follow(plan::Drawer);
                auto q=g.roomPlace(plan::Drawer);
                if(len(xy(q.point-g.p))<.313f&&!special){pad.honk=true;special=true;}
                return pad;
            }
            return {.bite=true};
        }
        bool flying=path==Window||path==FastWindow;
        if(!g.movie.all()){
            if(g.movie.aboard)return {};
            if(!g.movie.upstairs&&g.liftReady())return {.jump=!g.didJump};
            auto pad=follow(flying?plan::HighWindow:plan::FilmSet,g.onGallery());
            if(g.onGallery()&&g.movie.total()==2&&g.movie.breach<0&&g.p.y>cinema::doorY-.43f)
                pad=guide.chase.drive(g,v(-.576f,cinema::doorY+.29f),.76f,.712f,true);
            return pad;
        }
        if(flying){
            if(g.chute.cast>=0){
                guide.alt=path==FastWindow;
                if(g.chute.fruit<0){
                    Input pad=guide.chase.drive(g,v(marquee::x,4.03f),.91f,.81f,true);
                    pad.jump=g.chute.bounce>=0&&!g.didJump;
                    return pad;
                }
                return guide.spring(g);
            }
            if(g.time-g.movie.film<1.13f)return {.bite=true};
            auto pad=guide.chase.drive(g,g.windowLead().point,.933f,1.f,true);
            if(g.onTrack()){
                pad=guide.chase.drive(g,v(marquee::x,2.04f),1,.69f,path==Window);
                pad.sprint=path==FastWindow;
            }
            return pad;
        }
        if(g.movie.broken<0){
            if(g.time-g.movie.film<.85f)return {};
            if(!cinema::fragile(g.p,.041f))
                return guide.chase.drive(g,cinema::heart,.61f,.92f,false);
            return {.bite=path==CrackFloor,.honk=path==Projector};
        }
        if(g.streetTime>=0){
            if(g.canProject()&&g.time-g.streetTime>.517f&&!special){special=true;return {.honk=true};}
            return guide.chase.drive(g,v(0,9),.87f,.68f,true);
        }
        return guide.film(g);
    }
    bool done(const Game& g)const{
        switch(path){
            case SideBite:case SideCharge:return g.streetTime>=0&&g.p.y>1.f;
            case Window:case FastWindow:return g.goldCount()==5;
            case Knobs:
                // The rightmost handle can be the first to open. Start the
                // settling interval at the last pull, whichever drawer it was.
                if(!g.roomDone(plan::Drawer))return false;
                for(float opened:g.kit.opened)if(g.time-opened<=.91f)return false;
                return true;
            default:return g.projecting()&&g.p.y>2.f;
        }
    }
};
}
