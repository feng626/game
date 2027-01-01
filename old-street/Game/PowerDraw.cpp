#include "Play.hpp"
#include "PowerField.hpp"

namespace alley {
// Appended after the existing street models. These are ordinary reusable
// meshes, with no new shader branches, per-fragment lights or textures.
void Scene::buildPowerArt(){
    auto& a=toolArt;
    const Mat water(0x62c5df,Glaze,.46f,.24f,.06f),foam(0xe1f7eb,Enamel,.31f,.37f);
    a.jet=model([&]{
        rod(-Z*.5f,Z*.5f,.79f,water,6,1.f);
        rod(v(.19f,.7f,-.49f),v(.24f,.91f,.49f),.17f,foam,4,.14f);
    });
    a.cable=model([&]{
        rod(-Z*.5f,Z*.5f,1,Mat(0x543b2d,WornSteel,.4f,.58f,.46f),6);
        rod(v(.3f,.78f,-.5f),v(.3f,.78f,.5f),.29f,Mat(0xd59c44,BrightMetal,.2f,.34f,.57f),4);
    });
    a.cuff=model([&]{ring(O,Z,1,.134f,Mat(0xf5e6bf,BrightMetal,.35f,.34f,.27f),12,4);});
    a.tip=model([&]{
        rod(-Z*.5f,Z*.5f,.64f,steel(0xe6d7b2),6,.92f,true);
        rod(-Z*.36f,-Z*.13f,.93f,Mat(0xc64828,Enamel,.34f,.48f),6,.95f);
    });
    a.ice=model([&]{
        // Nearly flat, with separate milky chipped edges. Keep all cracks
        // in the actual surface so that distant ice cannot z-fight.
        V hub=v(.14f,-.21f,.081f);
        const V edge[]={{.96f,0,.035f},{.48f,.83f,.072f},{-.49f,.86f,.055f},
            {-.93f,.04f,.109f},{-.5f,-.84f,.039f},{.51f,-.824f,.083f}};
        for(int i=0;i<6;++i){
            V a0=edge[i],b0=edge[(i+1)%6];
            V lo=xy(a0)-Z*.13f,end=xy(b0)-Z*.13f;
            V chip=mix(a0,hub,(i%3)?.058f:.16f);
            tri(hub,chip,b0,Mat(i%2?0x97d6e0:0xa2dfdf,Glaze,.52f,.31f,.04f));
            tri(chip,a0,b0,foam);
            quad(lo,end,b0,a0,water);
        }
    });
    a.crest=model([&]{
        // Travel direction is local +Y. An off-centre breaking lip leaves
        // the silhouette of the actual boat and its original wash readable.
        auto section=[](float x){
            float y=.15f-.39f*x*x;
            float h=(.23f+.06f*x)*(1.f-.88f*fabsf(x));
            return std::array<V,4>{v(x,y-.18f,-.067f),v(x,y,h),v(x,y+.058f,h*.91f),v(x,y+.14f,-.068f)};
        };
        auto last=section(-1);
        for(int k=1;k<=8;++k){
            auto next=section(-1+.25f*k);
            for(int j=0;j<3;++j)quad(last[j],next[j],next[j+1],last[j+1],j==1?foam:water);
            last=next;
        }
    });
    a.curl=model([&]{ring(O,Z,1,.025f,foam,16,4,pi*.72f);});
}

void Game::drawPower(Shot& out)const{
    using worldPower::Move;
    if(!worldPower::live(*this))return;
    auto& s=tools;auto& a=scene->toolArt;auto& list=out.moving;
    float age=time-s.birth,t=clamp(age/s.duration);
    float fade=1.f-smooth(.74f,1.f,t);
    if(fade<.013f)return;
    float size0=s.length,stroke=clamp(.0095f*size0,.008f,.31f)*fade;
    float radius=clamp(size0*.052f,.035f,2.2f);
    V lip=mouth(),right=v(s.axis.y,-s.axis.x);
    auto line=[&](int mesh,V from,V to,float r){
        float d=len(from-to);
        if(d>.001f&&r>.0001f)list.add(mesh,along(from,to)*scale(v(r,r,d)));
    };
    auto cable=[&](V from,V to,float sag){
        V mid=(from+to)*.5f-Z*std::min(sag,len(to-from)*.12f);
        line(a.cable,from,mid,stroke);
        line(a.cable,mid,to,stroke);
        list.add(a.cuff,trans(to)*rx(pi*.47f)*scale(radius*fade));
    };
    auto curl=[&](V at,float r,float angle,int tint){
        if(r>.005f)list.add(a.curl,trans(at)*rz(angle)*scale(v(r,r,r*.55f)),w4(color(tint),1.f));
    };
    if(s.move==Move::Frost){
        if(s.origin.y+s.reach>quay&&fabsf(s.origin.z-waterZ)<s.reach*.62f){
            float pad=std::min(23.f,.346f*s.reach);
            for(int i=0;i<(compact?4:7);++i){
                float phi=(i-1)*(compact?tau/3:tau/6)+.16f;
                V q=xy(s.origin)+Z*(waterZ+.072f);
                if(i)q+=heading(phi)*pad*1.764f;
                float f=smooth(.0f,.33f,age-(i?.092f:.0f));
                float r=std::min(pad*(i?.83f:1.f)*fade*f,q.y-quay-.14f);
                if(r>.057f)list.add(a.ice,trans(q)*rz(.38f+(i%3)*pi/3)*scale(v(r,r,clamp(r*.44f,.21f,2.3f))));
            }
        }
        for(int i=0;i<s.count&&i<(compact?4:8);++i){
            int j=s.slots[i].id;
            if(!powerHolds(j))continue;
            V q=town[j].pos+Z*(scene->sites[j].half.z*.36f+.05f);
            float r=scene->envelope[j].planar;
            curl(q,r*1.027f,.19f,0x86e6ff);
            if(!compact)curl(q+Z*(r*.051f),r*1.042f,pi+.12f,0xb9f3ff);
        }
        if(!s.count&&age<.44f)curl(s.origin+Z*(size0*.17f),size0*(.71f+t),t,0x96dffc);
        return;
    }
    if(s.move==Move::Hoist){
        V top=worldPower::boom(*this);
        V mount=p+(heading(yaw)*.29f+Z*.23f)*size0;
        line(a.tip,mount,top,stroke*3.62f);
        if(s.load.site>=0)cable(top,s.load.point,.021f*size0);
        else cable(top,top-Z*(size0*.128f),0);
        return;
    }
    if(s.move==Move::Train||s.move==Move::Magnet||s.move==Move::Vacuum){
        V lead=lip;
        for(int i=0;i<s.count;++i){
            const auto& target=s.slots[i];
            if(target.id<0||!target.held||gone(target.id))continue;
            V q=target.point;
            if(s.move==Move::Train){
                const auto& lot=scene->sites[target.id];
                V hub=town[target.id].pos+Z*(lot.half.z*.66f);
                V dir=unit(xy(hub-lead));
                cable(lead,hub-dir*std::min(lot.half.x,lot.half.y),size0*.067f);
                lead=hub;
            }else{
                V d=q-lip;
                float f=.2f+.67f*(1.f-fmodf(age*2.4f+.28f*i,1.f));
                V shaft=lip+d*f;
                line(scene->sparkle[s.move==Move::Magnet],shaft,shaft-d*.148f,stroke*1.37f);
            }
        }
        if(s.move==Move::Magnet){
            for(int k:{-1,1})curl(lip+right*(size0*.18f*k),size0*(.13f+.11f*t),yaw+k*pi*.5f,0xa8e3ec);
        }else if(!s.carrying)curl(lip,size0*(.22f+.19f*fade),-yaw-t*2.f,0xffda9e);
        return;
    }
    if(s.move==Move::Hose){
        // Aim at the already resolved contact, not an unbounded beam.
        int shown=0;
        for(int i=0;i<s.count&&shown<(s.owner==Body::Sprinkler?3:1);++i){
            auto& target=s.slots[i];
            if(target.id<0||gone(target.id)||(!target.held&&age>.17f))continue;
            V q=target.point;
            if(len2(q-lip)>s.reach*s.reach||
               (s.owner==Body::Firetruck&&dotp(q-lip,heading(yaw))<0))continue;
            V head=mix(lip,q,smooth(.0f,.118f,age));
            V mid=mix(lip,head,.51f)+Z*(len(head-lip)*.083f);
            line(a.jet,lip,mid,stroke*1.89f);
            line(a.jet,mid,head,stroke*2.36f);
            curl(head+Z*stroke,radius*1.37f,age*5.f,0xb5efff);
            ++shown;
        }
        if(!shown)for(int k:{-1,1})
            line(a.jet,lip,lip+(s.axis*.45f+right*(k*.072f)+Z*.083f)*size0,stroke*1.64f);
        return;
    }
    if(s.move==Move::Wake){
        for(int sign:{-1,1}){
            V dir=worldPower::bow(s.owner)?unit(s.axis+right*(sign*.44f)):right*sign;
            V q=s.origin+dir*(s.reach*(.16f+.77f*smooth(0.f,1.f,t)));
            V side=v(dir.y,-dir.x);
            float width=std::min(36.f,size0*(.39f+.52f*t));
            if(q.y>quay+width*fabsf(side.y)&&fabsf(s.origin.z-waterZ)<size0*.82f){
                q.z=waterZ+.063f;
                list.add(a.crest,basis(side,dir,Z,q)*scale(v(width,width*.62f,width*.64f*fade)));
            }else{
                // A boat on the hill still has its whistle. Never draw a
                // sheet of water across a street or the deck of a bridge.
                V bank=s.origin+dir*size0*(.57f+.52f*t);
                bank.z=ground(bank.y)+.11f*size0;
                curl(bank,width*.45f,.47f+t*sign,0xd1f3ec);
            }
        }
        return;
    }
    if(s.move==Move::Bore||s.move==Move::Shear){
        V q=lip+s.axis*size0*.215f;
        if(s.count&&s.slots[0].id>=0)q=s.slots[0].point;
        V dir=unit(q-lip);
        float push=s.move==Move::Shear?smooth(.04f,.24f,age):.5f-.5f*cosf(age*tau/.184f);
        if(s.move==Move::Shear){
            V cross=lip+dir*std::min(len(q-lip),size0*.49f);
            for(int k:{-1,1})line(a.tip,lip+right*(k*size0*.079f),
                cross+right*(k*size0*mix(.17f,-.095f,push)),stroke*1.52f);
        }else{
            V bit=lip+dir*std::min(len(q-lip),(.17f+.26f*push)*size0);
            line(a.tip,lip,bit,stroke*5.f);
        }
        if(!relaxed&&s.count&&s.slots[0].id>=0)for(int k:{-1,1}){
            V end=q+(right*k+Z*(.62f+push))*(.076f*size0);
            line(scene->sparkle[0],mix(q,end,.33f),end,stroke*.94f);
        }
        return;
    }
    if(s.move==Move::Wind||s.move==Move::Ram){
        V from=s.move==Move::Ram?p:s.origin;
        float travel=(worldPower::drawsIn(s)?1.f-t:t)*size0;
        for(int k:{-1,1}){
            V q=from+s.axis*(.29f*size0+travel)+right*(k*.32f*size0)+Z*(.27f*size0);
            curl(q,.19f*size0*fade,k*1.7f+t,0xd2efe1);
        }
        return;
    }
    // Other families use a short local pulse. The bell resets radius on
    // each real beat rather than drawing three rings for one application.
    float wave=s.move==Move::Chime?fmodf(age,.38f)/.38f:t;
    V center=s.origin+Z*(size0*(.14f+(s.move==Move::Steam?.4f:.054f)*wave));
    float r=size0*(.45f+wave);
    curl(center,r,.33f+wave,0xf4d99d);
    if(!compact&&!relaxed)curl(center,r,pi+.33f+wave,0xffe0ab);
}
}
