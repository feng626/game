#include "Play.hpp"

namespace alley {
float Game::insetHeight()const{
    if(body==Body::Case)return .416f*size;
    if(body==Body::Toy)return .494f*size;
    return size*clamp(scene->rig[int(body)].height,.46f,1.18f);
}
bool Game::outgrewInset()const{
    return !big()&&!brokenShop()&&(insetHeight()>wicket::height*wicket::rows||
           1.74f*radius()>=wicket::high-wicket::low);
}
void Scene::deliveryDoor(){
    using namespace wicket;
    Mat raw=wood(0xcd9563,.43f),coat=Mat(0x38745f,Stencil,.61f,.762f).rotUV().edge(.21f),
        dust=wood(0x9f693c,.32f),cap=steel(0xb29364,.62),hinge=steel(0x554436,.47);
    Random r{8379492};
    constexpr int n=9;
    float edge[columns][wicket::rows+1][n+1];
    for(int i=0;i<columns;i++)for(int h=0;h<=wicket::rows;h++)for(int k=0;k<=n;k++)
        edge[i][h][k]=wicket::height*h+(h==0||h==wicket::rows||k==0||k==n?0:r.rnd(-.029,.032));
    for(int i=0;i<columns;i++)for(int j=0;j<wicket::rows;j++)slat[slot(i,j)]=model([&]{
        float x=low+i*width;
        auto corner=[&](int h,int k,int side){
            return v(x+.00059f+(width-.00118f)*k/n,.031f*side,edge[i][h][k]);
        };
        for(int k=0;k<n;k++){
            for(int s:{-1,1})
                quad(corner(j,k,s),corner(j,k+1,s),corner(j+1,k+1,s),corner(j+1,k,s),coat,Y*s);
            for(int h:{j,j+1}){
                V p=corner(h,k,-1),q=corner(h,k+1,-1);
                quad(p,q,corner(h,k+1,1),corner(h,k,1),r.integer(3)?raw:dust,unit(crossp(q-p,Y))*(h==j?-1:1));
            }
        }
        for(int k:{0,n}){
            int s=k?1:-1;
            quad(corner(j,k,-1),corner(j,k,1),corner(j+1,k,1),corner(j+1,k,-1),dust,X*s);
            for(int y:{-1,1}){
                V from=corner(j,k,y);
                rod(from,corner(j+1,k,y),.0016,paint(0x214635,.31),5);
            }
        }
        for(int s:{-1,1}){
            V a=panel(i,j)+Y*s*.032;
            if(i==0||i==columns-1){
                block(a+X*(i==0?-.036:.036),v(.031,.034,wicket::height),paint(0x314e48,.357),.001);
                if(j==1||j==4){
                    V h=a+Y*.019*s;
                    block(h,v(.091,.009,.072),hinge,.003);
                    for(int n:{-1,1})rod(h+X*.031*n,h+X*.031*n+Y*.008*s,.006,cap,7,-1,true);
                }
            }
            if(j==0||j==wicket::rows-1){
                V pin=a+Z*(j==0?-.026:.026);
                rod(pin,pin+Y*.005*s,.0078,cap,9,-1,true);
                block(pin+Y*.005*s,v(.011,.00062,.0017),hinge);
            }
            for(int k=0;k<5;k++){
                V fleck=a+v(r.rnd(-.051,.044),-.0008*s,r.rnd(-.049,.048));
                tri(fleck,fleck+X*r.rnd(.0007,.0043),fleck+Z*r.rnd(.004f,.028f),raw,Y*s);
            }
        }
    });
    panelWhole=joined(slat[0],slat[wicket::total-1]);
}
bool Game::fitsInset(float x,float z,float width,float h)const{
    using namespace wicket;
    if(brokenShop())return true;
    if(x-width<low||x+width>high||z+h>wicket::height*wicket::rows)return false;
    for(int i=0;i<columns;i++){
        if(low+wicket::width*(i+1)<=x-width||low+wicket::width*i>=x+width)continue;
        for(int j=0;j<wicket::rows;j++){
            if(j*wicket::height>=z+h+.011f||wicket::height*(j+1)<z-.018f)continue;
            if(!inset.missing(slot(i,j)))return false;
        }
    }
    return true;
}
Game::Passage Game::insetLane(float z)const{
    using namespace wicket;
    Passage out{inset.markX,false};
    const float half=.87f*radius(),h=insetHeight();
    if(brokenShop()||big())return {wicket::center,true};
    if((inset.gap[0]|inset.gap[1])==0||half*2>=high-low||z+h>wicket::height*wicket::rows)return out;
    // Resolve *continuous* open strips instead of testing a grid of points.
    // The old quarter-board probes could miss a narrow but legal crossing.
    // A return trip with a taller body may require widening the old notch.
    float closest=1.e6f;
    int start=0;
    for(int i=0;i<=columns;i++){
        bool solid=i==columns;
        for(int j=0;j<wicket::rows&&!solid;j++){
            if(j*wicket::height>=z+h+.011f||wicket::height*(j+1)<z-.018f)continue;
            solid=!inset.missing(slot(i,j));
        }
        if(!solid)continue;
        float l=low+start*wicket::width+half,r=low+i*wicket::width-half;
        if(r>l){
            float margin=std::min(.027f,(r-l)*.48f);
            float x=clamp(p.x,l+margin,r-margin),cost=fabsf(x-p.x);
            if(cost<closest&&fitsInset(x,z,half,h)){
                out={x,true};closest=cost;
            }
        }
        start=i+1;
    }
    if(out.clear)return out;
    // Of the lanes through the existing hole, show the one with the least
    // wood left to chew. This is a cue only. Aim and cutting still use yaw.
    int span=std::max(1,int(ceilf((2.f*half+.0001f)/wicket::width)));
    for(int i=0;i+span<=columns;i++){
        float x=low+(i+span*.5f)*wicket::width;
        float effort=fabsf(x-p.x);
        for(int c=i;c<i+span;c++)for(int j=0;j<wicket::rows;j++){
            if(j*wicket::height>=z+h+.011f||wicket::height*(j+1)<z-.018f)continue;
            if(!inset.missing(slot(c,j)))effort+=high-low+.1f;
        }
        if(effort<closest){out.x=x;closest=effort;}
    }
    return out;
}
void Game::touchInset(){
    using namespace wicket;
    float r=radius();
    if(p.x<low-r||p.x>high+r||p.z>.952f||big())return;
    if(p.x<low&&p.x+r<=low+.019f)return;
    float half=.87f*r;
    if(fitsInset(p.x,p.z,half,insetHeight())){
        if(inset.opened<0&&fabsf(p.y)<.041f+r&&unlockedSide()){
            // Changing to a smaller toy can make an old slot passable.
            inset.opened=time;inset.markX=p.x;
        }
        return;
    }
    float dir=p.y>.0f?1.f:-1.f;
    const float plane=.039f+r;
    if(fabsf(p.y)>=plane)return;
    // Sliding along the front should guide a player into the gap, not pin it to the jamb.
    if(p.x<low&&dir*velocity.y>-.06f){
        p.x=std::min(p.x,low-r);velocity.x=std::min(.0f,velocity.x);return;
    }
    if(inset.opened>=0&&velocity.y*dir<0&&fabsf(velocity.x)<.43f){
        auto lane=insetLane(p.z);
        if(lane.clear&&fabsf(lane.x-p.x)<r+.153f){
            p.x=mix(p.x,lane.x,.059f);
            if(fitsInset(p.x,p.z,half,insetHeight()))return;
        }
    }
    p.y=dir*plane;
    velocity.y=dir*std::max(.0f,dir*velocity.y);
    if((inset.opened<0||outgrewInset())&&hintDelay<=0&&streetTime<0&&!toyHunt){
        notify(outgrewInset()?"绿门太小，换个矮形态或走正门":
               unlockedSide()?"按 J 咬，或退两步按住 ⇧ 加速冲过来":"先吃一只发条玩具和地上的零件",1.81f);
        hintDelay=3.51f;
    }
}
bool Game::biteInset(float reach,bool pound,bool pressed){
    using namespace wicket;
    if(toyHunt||brokenShop()||big()||p.x<low+.025f||p.x>high+.106f||fabsf(p.y)>reach+.052f)return false;
    if(!unlockedSide()){
        if(pressed&&hintDelay<=0){notify("先吃一只发条玩具，吃够零件再来",1.94f);hintDelay=2.24f;}
        return false;
    }
    if(fitsInset(p.x,p.z,radius()*.87f,insetHeight())&&!pound&&len(velocity)>.07f)return false;
    if(!pound&&(p.y<0?1.f:-1.f)*cosf(yaw)<-.443f)return false;
    float target=clamp(p.x+.061f*sinf(yaw),low+.088f,high-.088f);
    V at=v(target,0,clamp(p.z+size*.244f,.086f,.879f));
    float best=1e6;int pick=-1;
    for(int i=0;i<columns;i++)for(int j=0;j<wicket::rows;j++){
        int id=slot(i,j);if(inset.missing(id))continue;
        V d=panel(i,j)-at;
        float score=d.x*d.x+.673f*d.z*d.z;
        if(score<best){best=score;pick=id;}
    }
    if(pick<0||best>reach*reach+.021f)return false;
    int cut=pound||yard.force>0?12:isBus()?5:3;
    int removed=0;
    auto shed=[&](int id){
        inset.gap[id/32]|=1u<<(id%32);inset.brokenAt[id]=time;removed++;
    };
    // Select neighbouring patches at the jaw height. Continuing to hold bite grows
    // this crater on the same side, and a jumping bite can deliberately remove the top.
    V pivot=panel(pick%columns,pick/columns);
    for(int k=0;k<cut;k++){
        int near=-1;best=1e6;
        for(int i=0;i<columns;i++)for(int j=0;j<wicket::rows;j++){
            int id=slot(i,j);if(inset.missing(id))continue;
            V d=panel(i,j)-mix(at,pivot,.36f);
            float e=len2(d)+.163f*std::max(.0f,fabsf(d.x)-.166f);
            if(e<best){best=e;near=id;}
        }
        if(near<0||best>reach*reach+.046f)break;
        shed(near);
    }
    if(!removed)return false;
    // Planks hang from the brass rail. A hanging island without a rail nail detaches.
    for(int i=1;i<columns-1;i++){
        bool hung=true;
        for(int j=wicket::rows-1;j>=0;j--){
            int k=slot(i,j);if(inset.missing(k)){hung=false;continue;}
            if(!hung&&inset.missing(k-1)&&inset.missing(k+1))shed(k);
        }
    }
    inset.last=time;
    inset.markX=target;
    biting=0;bites++;impact=.629f;lockAngle=atan2f(target-p.x,-p.y);safeTurn=.135f;
    if(firstBite<0)firstBite=time;
    countBite();swallowed++;pickup="绿漆门板";growth=.815f;
    emit(removed>=6?Sound::Crate:Sound::Split,.676f,.855f+.039f*(pick%7));
    spray(at,unit(p-at),Chip,15,1.218f);
    Passage lane=insetLane();
    if(lane.clear)inset.markX=lane.x;
    if(lane.clear&&inset.opened<0){
        inset.opened=time;bump=.523f;
        emit(Sound::Spring,.49f,.936f);emit(Sound::Chime,.38f,1.24f);
        notify("外面就是长坡，直接钻出去！",2.18f);
    }
    return true;
}
void Game::sideDeparture(){
    // This is the independent street route for a wind-up toy. The bus remains on its
    // stool until eaten, even if the player comes back hours later with the whole shop.
    if(isBus())return;
    inset.departed=time;busTime=time;charge=1;growth=1;door=1;
    radioBox.lift=radioBox.lift<0?time:radioBox.lift;
    emit(Sound::Ratchet,.73f,1.27f);
    spray(p+Z*.103,-Y,Glint,22,1.03f);
}
void Game::drawInset(Shot& out)const{
    if(brokenShop()||len2(p)>2025)return;
    using namespace wicket;
    drawPanels(out);
    bool crossed=(p.y<0)!=(out.cam.eye.y<0);
    if(inset.last<0){
        out.moving.add(scene->panelWhole,matrix_identity_float4x4,V4{1,1,1,crossed?2.25f:1.f});
        return;
    }
    float age=time-inset.last;
    float shake=.026f*expf(-11.12f*age)*sinf(age*53.f);
    M wobble=trans(Z*.952f)*rx(shake)*trans(-Z*.952f);
    for(int i=0;i<columns;i++)for(int j=0;j<wicket::rows;j++){
        int k=slot(i,j);V center=panel(i,j);
        V4 tint={1.f,1.f,1.f,crossed?2.25f:1.f};
        if(!inset.missing(k)){out.moving.add(scene->slat[k],wobble,tint);continue;}
        if(inset.brokenAt[k]<=0)continue;
        float t=(time-inset.brokenAt[k])/(.482f+.028f*(k%8));
        if(t>=1)continue;
        float a=sin(t*pi),spin=.527f+.116f*(k%9);
        float side=k%2?1.f:-1.f;
        V pivot=center+v(side*.097f*t,sinf(k*7.19f)*t*.281f,.176f*a-.63f*t*t);
        pivot.z=std::max(.033f,pivot.z);
        pivot=mix(pivot,mouth(),smooth(.167f,.997f,t));
        float size=1.f-smooth(.113f,.986f,t);
        if(size>.022f)out.moving.add(scene->slat[k],trans(pivot)*ry(spin*t*side)*rx(t*3.51f)*scale(size)*trans(-center));
    }
}
}
