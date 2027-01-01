#include "Play.hpp"

namespace alley {
M Game::postPose(int i)const{
    V start=foot(i),d=legOffset(i);
    // Keep the cut in the original post frame. From release onwards the
    // descending seat must no longer stretch the post or carry it upward.
    M mount=fall<=0?seatPose():pose(stoolCenter()+Z*topZ,stoolYaw)*ry(stoolTilt+.059f*throwSide);
    V end=pt(mount,v(d.x*.879f,d.y*.813f,-.016f));
    float length=len(end-start);
    M upright=along(start,end,-Y)*trans(-Z*(.5f*length))*scale(v(1,1,length/(topZ-.02f)));
    if(fall<=0)return upright;
    int side=i&1?1:-1,j=i&2?1:-1;
    // On the low side the feet kick out from under the seat. The other
    // two posts unload a fraction later and tumble away from the rails.
    bool loaded=side==throwSide,braced=i==1||i==2;
    float delay=loaded?0.f:.042f;
    float age=std::max(0.f,fall-delay),stop=.48f+i*.032f;
    float travel=clamp(age/(stop-delay));
    float swing=clamp(age/(loaded?(i==brokenLeg?.116f:.120f):.392f)),release=smooth(0,.088f,age);
    float slide=mix(travel*(2-travel),smooth(0,1,travel),1.f-.70f*smooth(.02f,.15f,age));
    float spin=side*(i*.76f+.26f),roll=side*1.546f;
    // A half turn about the long axis lets a foot lead the tumble and
    // still puts its painted face on the correct side when it comes to rest.
    float twist=smooth(loaded?.103f:.042f,stop,fall);
    float flip=loaded?pi*side*twist:0.f;
    M turn=rz(flip-spin*twist)*ry((loaded?-roll:roll)*swing*(2-swing))*rz(-flip);
    V up=vec(turn,mix(vec(upright,Z),Z,release));
    V right=unit(crossp(vec(turn,mix(vec(upright,Y),Y,release)),up));
    V away=unit(crossp(up,right));
    // Match the centre and angle that shedWood hands to the edible pickup.
    V finish=stoolCenter()+v(side*(.483f+i*.125f),.271f*j+.104f,.035f);
    finish+=across(spin)*(.1375f*side);
    V base=mix(pt(upright,Z*.1375f),finish,slide)-up*.1375f;
    // Support the lowest corner, tapering out the socket at the sole
    // and matching the stored clearance once the timber lies flat.
    float support=.031f*(fabsf(right.z)+fabsf(away.z));
    support+=std::max(0.f,-up.z*(topZ-.02f));
    if(!loaded&&braced)
        base.x+=side*.146f*smooth(.0f,.105f,fall)*(1-smooth(.156f,.33f,fall));
    base.z=support-.031f*(fabsf(vec(upright,X).z)+fabsf(vec(upright,Y).z))*(1-smooth(0,.044f,fall));
    base.z+=smooth(.44f,stop,fall)*(finish.z-up.z*.1375f-.031f*fabsf(sinf(roll)));
    if(!braced){
        float flight=clamp(age-(loaded?.125f:.073f),0.f,.151f);
        base.z+=4.905f*flight*(.151f-flight);
    }
    return basis(right,away,up,base);
}
void Game::mill(Woodwork& stock,int id,bool eject){
    if(!stock.count)return;
    bool sill=id==4;
    float h=(topZ-.02f)*.5f;
    auto board=sill?joint::timber(Z*(ledge*.5f),v(doorHalf,.0585f,ledge*.5f),.005f,wood(0x996440,.83f)):
                    joint::timber(Z*h,v(.031f,.031f,h),.0035f,wood(0xbb7a43).rotUV());
    std::vector<joint::Solid> holes;
    holes.reserve(stock.count);
    stock.plate=true;
    for(int n=0;n<stock.count;n++){
        const auto& a=stock.stroke[n];
        Mat grain=sill?wood(0xf6bd77,.29f):wood(0xf6c383,.221f).rotUV();
        holes.push_back(joint::scoop(a.center,a.extent,a.direction,id*37+n+97,grain));
        // The exposed faces have reversed normals on the remaining stock.
        // A pale torn lip catches the light above a darker undercut.
        for(auto& face:holes.back().planes){
            float top=smooth(-.68f,.45f,-face.normal.z);
            int fibre=blend(0x9b542d,0xffe7ac,top);
            face.material.col=blend(face.material.col,fibre,.71f);
        }
        if(!sill&&holes.back().contains(v(0,-.031f,.198f),.021f))stock.plate=false;
    }
    auto result=joint::cut(board,holes,eject);
    stock.piece=std::move(result.piece);
    if(result.sliver){
        M base=sill?matrix_identity_float4x4:postPose(id);
        joinery.chips.push_back({result.sliver,base,time});
        lastBite=pt(base,result.sliver->bounds.center());
        breakSurface(lastBite,Break::Timber,sill?.36f:.219f);
        spray(lastBite,unit(p-lastBite),Chip,sill?15:7,sill?1.51f:.869f);
    }
}
void Game::carveLeg(int i,bool scrape){
    auto& timber=joinery.legs[i];
    if(timber.count==Woodwork::capacity||(scrape&&timber.count>0))return;
    // Work in the leaning leg's own coordinates so a cut goes with the plank
    // through the collapse, its landing and its eventual trip into the mouth.
    M toLocal=simd_inverse(postPose(i));
    V where=pt(toLocal,mouth());
    V approach=unit(xy(pt(toLocal,p)));
    if(len2(approach)<.25f)approach=-Y;
    // Bias the scoop toward the teeth that actually brushed the corner.
    // Keeping its axis on the post lets even a shallow scrape cut solid wood.
    V tangent=v(-approach.y,approach.x);
    float offset=clamp(.21f*dotp(where,tangent),-.014f,.014f);
    approach=unit(approach*.031f+tangent*offset);
    float level=clamp(where.z,.041f,.236f);
    int strength=std::clamp(4-legHealth[i],0,4);
    float depth=scrape?.0042f:.0139f*strength+.003f;
    if(strength==4)depth=.074f;
    float width=scrape?.018f:.034f+.0046f*strength;
    float height=scrape?.011f:.029f+.0056f*strength;
    float radius=.031f/std::max(fabsf(approach.x),fabsf(approach.y));
    V center=approach*(radius+width-depth)+Z*level;
    if(strength==4){
        width=.058f;center=Z*level;
    }
    timber.stroke[timber.count++]={center,v(width*1.12f,width,height),atan2f(approach.x,approach.y)};
    joinery.touched=i;joinery.knock=time;
    mill(timber,i,true);
    if(scrape)emit(Sound::SnapDry,.39f,1.27f,earPan(foot(i)));
}
void Game::carveSill(int force){
    auto& timber=joinery.sill;
    if(fractured>=4||timber.count==Woodwork::capacity)return;
    float x=clamp(p.x+.094f*sinf(yaw),-.824f,.824f);
    float z=clamp(mouth().z,.031f,ledge+.002f);
    float sign=p.y>0?1.f:-1.f;
    fractured=std::min(4,fractured+force);
    if(fractured<4){
        float depth=.03f+.036f*fractured;
        V a=v(x,sign*(.149f-depth),z);
        timber.stroke[timber.count++]={a,v(.122f+fractured*.054f,.101f,.053f+.013f*fractured),
                                    clamp(sinf(yaw)*.264f,-.127f,.127f)};
        joinery.gap=clamp(x,-.484f,.484f);
    }else{
        // The last loaded fibres give way at the pressure point. Keep enough
        // timber at either jamb for the open door's hinge.
        joinery.gap=clamp(x,-.467f,.467f);
        timber.stroke[timber.count++]={v(joinery.gap,0,.062f),v(.517f,.245f,.247f),.0f};
    }
    mill(timber,4,true);
    if(chain>0)chainTTL=std::max(chainTTL,1.12f);
    impact=.55f;
    V point=v(x,0,z);
    emit(fractured>=4?Sound::Collapse:Sound::Wood,.79f,.798f+.037f*fractured,earPan(point));
    if(fractured>=4){
        notify("顺着你咬开的缺口冲出去！",2.04f);
        scatterParts(point,.86f,1.67f);
    }
}
void Game::drawPost(Shot& s,int i,M place)const{
    int first=joinery.fallen;
    float held=1.f;
    if(first>=0&&first+i<int(food.size())&&food[first+i].eaten>=0)
        held-=smooth(.01f,.127f,food[first+i].eaten*jawTempo());
    // shedWood hands off four posts followed by the front and back rails.
    // Two posts land across a brace. Unload it only as that food leaves.
    if((i==1||i==2)&&fall>.125f){
        float load=held;
        if(first>=0){
            int brace=first+3+i;
            if(brace>=int(food.size())||food[brace].kind!=RailPiece)load=0;
            else{
                float gone=clamp(food[brace].eaten/.094f);
                load*=1-gone*gone;
            }
        }
        if(load>0){
            float high=.0435f;
            if(fall<.565f){
                // Match the incoming arc to the height of the moving rail.
                float land=i==2&&throwSide<0?.465f:i==1&&throwSide>0?.326f:.293f;
                float f=smooth(0,.565f,std::max(fall,land));
                high=mix(.122f,.022f,f)+.0175f*sinf(f*pi)+.0215f*fabsf(cosf(f*pi));
                if(fall<land){
                    float t=fall-.125f;
                    high=t*(high/(land-.125f)+4.905f*(land-fall));
                }
            }
            float rest=smooth(.411f,.565f,fall);
            if(i==1){
                V heel=X*.031f;
                place=place*trans(heel)*ry(-.244f*load*rest)*trans(-heel);
                high-=.0435f*rest;
            }else place.columns[3].xy+=uv(.020f,.007f)*(load*rest);
            place.columns[3].z+=load*high;
        }
    }
    // Leave a pocket for the toy even if the player waits out its bounce.
    // The visible centre stays within the pickup disc and rejoins the jaw.
    if(fall>.215f&&held>0){
        float u=held*smooth(.215f,.548f,fall);
        if(i==0&&throwSide<0){
            V centre=pt(place,Z*.1375f);
            place=trans(centre+v(-.051f,.055f)*u)*rz(.5f*u)*trans(-centre)*place;
        }else if(i==1&&throwSide>0)
            place.columns[3].xy+=uv(.0175f,.050f)*u;
    }
    auto& piece=joinery.legs[i];
    if(piece.piece){
        s.carvings.push_back({piece.piece,place});
        if(piece.plate)s.moving.add(scene->plate,place);
    }else s.moving.add(scene->leg[std::clamp(4-legHealth[i],0,3)],place);
}
void Game::drawJoinery(Shot& out)const{
    auto& sill=joinery.sill;
    if(sill.piece){
        out.carvings.push_back({sill.piece,matrix_identity_float4x4});
        for(int j:{-1,1})for(int i=0;i<3;i++){
            V pin=v(j*(.48f+.19f*i),0,ledge+.0004f);
            bool present=true;
            for(int n=0;n<sill.count;n++){
                auto& a=sill.stroke[n];
                if(len2((pin-a.center)/a.extent)<1.042f)present=false;
            }
            if(present)out.moving.add(scene->sillNail,trans(pin));
        }
    }else out.moving.add(scene->trim[fractured>=4?2:fractured>=1?1:0]);
    for(auto& chip:joinery.chips){
        float f=(time-chip.born)*jawTempo()/.225f;
        if(f>=1.f||!chip.shape)continue;
        const auto& bounds=chip.shape->bounds;
        V pivot=bounds.center();
        V start=pt(chip.origin,pivot);
        float scaleDown=1-.996f*smooth(.032f,.964f,f);
        if(scaleDown<.01f)continue;
        float u=1-scaleDown;
        float strength=1-.78f*smooth(.49f,1.64f,len(bounds.size())/size);
        scaleDown*=1+strength*u*(1+u); // 1-u³ for small chips
        // Use the real cut volume. A broad section tips over the lower edge at
        // the jamb. A post shaving jumps out of the grain along the struck face.
        bool broad=bounds.size().x>.11f;
        float t=clamp(f)*.225f;
        float release=smooth(.025f,.38f,f),take=smooth(.34f,.965f,f);
        float force=relaxed?.52f:1.f;
        V pull=unit(xy(p-start));
        V at=start;
        M turn;
        if(broad){
            float sign=start.x<0?-1.f:1.f;
            V pin=v(sign<0?bounds.l.x:bounds.h.x,bounds.h.y,bounds.l.z);
            float slope=std::min(.34f,.123f/bounds.size().x);
            turn=ry(sign*slope*force*release)*rx(-.82f*force*release);
            at+=pin-pivot+vec(turn,pivot-pin)*scaleDown;
            float air=std::max(0.f,t-.077f);
            at+=pull*(air*.31f)+Z*(4.905f*air*(.119f-air));
        }else{
            V grain=xy(vec(chip.origin,xy(pivot)));
            V outward=unit(pull+grain*22.f);
            if(len2(outward)<.5f)outward=-heading(yaw);
            V axis=unit(crossp(Z,outward));
            float angle=force*(1.12f*release+.64f*take);
            turn=basis(rot(X,axis,angle),rot(Y,axis,angle),rot(Z,axis,angle));
            at+=outward*(t*.59f*force)+Z*(4.905f*t*(.202f-t));
        }
        at=mix(at,mouth(),take);
        M spin=trans(at)*turn*rz(.81f*force*take)*scale(scaleDown)*trans(-start)*chip.origin;
        out.carvings.push_back({chip.shape,spin});
    }
}
}

