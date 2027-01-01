#include "Play.hpp"
namespace alley {
namespace {
namespace c=cinema;
// Flex and release use the same load field and the same physical board pivot.
M loadedBoard(int i,const c::Show& movie,float elapsed,float retain=1.f){
    V center=c::board(i);
    float flex=movie.strain(center,elapsed)*retain;
    float gradientX=movie.strain(center-X*.059f,elapsed)-movie.strain(center+X*.059f,elapsed);
    float gradientY=movie.strain(center-Y*.097f,elapsed)-movie.strain(center+Y*.097f,elapsed);
    float split=smooth(.0f,.173f,elapsed-len(xy(center-movie.hammer))*.117f)*retain;
    float release=(movie.hits-1+split)*.0037f*retain;
    V offset=unit(xy(center-movie.hammer))*release;
    return trans(center+offset-Z*flex)*ry(-gradientX*6.93f*retain)*
        rx(gradientY*4.63f*retain)*scale(v(1-release*.83f,1-release*.91f,1))*trans(-center);
}
masonry::Block newPlank(int id,const c::Show& movie){
    Random splint{uint32_t(11239+id*8711)};
    masonry::Block b;
    b.piece=id;b.local=c::board(id)-Z*.031f;
    V rel=xy(b.local-movie.hammer);
    // Nails at the ends of each board hold a little longer than a split
    // across a short edge. The front propagates faster along the grain.
    float delay=.012f+std::min(.253f,len(rel*v(.276f,.142f)))+splint.rnd(.0f,.036f);
    b.age=-delay;
    M loaded=loadedBoard(id,movie,.276f+delay);
    b.center=pt(loaded,b.local);
    b.axes=basis(unit(vec(loaded,X)),unit(vec(loaded,Y)),unit(vec(loaded,Z)));
    b.half=v(c::width*.488f,c::length*.482f,.0305f);
    b.radius=len(b.half);b.invMass=1;
    V sq=b.half*b.half;
    b.invMoment=3.f/(sq.yzx+sq.zxy);
    V d=unit(rel+splint.box(.112f,.112f,0));
    float load=1-smooth(.07f,.91f,len(rel));
    float kick=splint.rnd(.36f,1.03f);
    float lift=splint.rnd(.11f,.63f);
    b.speed=d*kick+Z*mix(lift,-1.43f,load);
    b.omega=crossp(Z,d)*(.88f+load*2.77f)+splint.box(5.6f,4.32f,2.84f);
    return b;
}
Food resting(const masonry::Block& b){
    V face=vec(b.axes,X);
    float yaw=atan2f(-face.y,face.x);
    Food f{v(b.center.x,b.center.y,.032f),RailPiece,yaw,1};
    f.roll=vec(b.axes,Z).z<0.f?pi:0.f;
    return f;
}
M falling(const masonry::Block& b,float age,float vanish){
    V p=b.center;M axes=b.axes;
    if(c::kept(b.piece)&&age>1.12f){
        // Six accessible scraps stay on the floor when the pile clears.
        // Carry the nearest side (including the darker underside) into Food.
        auto food=resting(b);
        float u=smooth(1.12f,1.335f,age);
        p=mix(p,food.p,u);
        M target=rz(-food.angle)*rx(food.roll);
        axes=simd_matrix4x4(simd_slerp(simd_quaternion(axes),simd_quaternion(target),u));
        V low=simd_abs(vec(simd_transpose(axes),Z));
        p.z=std::max(p.z,dotp(low,b.half));
    }
    if(vanish>0)p.z*=1-vanish;
    return trans(p)*axes*scale(1-vanish)*trans(-b.local);
}
}
void Game::advanceBoards(float age,bool audible){
    if(age<0||age>=2.81f){
        if(!stageFall.wood.empty())stageFall={};
        return;
    }
    int steps=int(std::round(std::min(1.11f,age)/stepTime));
    if(stageFall.release!=movie.broken||stageFall.steps>steps||stageFall.wood.empty()){
        stageFall={};stageFall.release=movie.broken;
        stageFall.wood.reserve(c::parts);
        for(int i=0;i<c::parts;i++)stageFall.wood.push_back(newPlank(i,movie));
    }
    while(stageFall.steps<steps){
        masonry::drop(stageFall,stepTime);
        if(stageFall.taps>=5)continue;
        for(const auto& b:stageFall.wood){
            if(b.impact<=stageFall.last+.052f||b.impact<0)continue;
            if(audible&&len2(p-b.center)<19.f)
                emit((b.piece%2)?Sound::Clack:Sound::Wood,.28f-.024f*stageFall.taps,
                     .798f+.104f*(b.piece%6),earPan(b.center));
            stageFall.last=b.impact;stageFall.taps++;
            break;
        }
    }
}
void Game::landBoards(){
    if(food.size()+cinema::keep>760||movie.fallen>=0)return;
    if(stageFall.wood.empty())advanceBoards(1.34f,false);
    movie.fallen=int(food.size());
    for(int part:cinema::saved)food.push_back(resting(stageFall.wood[part]));
}
void Game::drawCinema(Shot& out)const{
    namespace c=cinema;
    if(!hasLoft()||len2(p-v(0,-2.71f))>1012.f)return;
    const auto& a=scene->gallery;
    auto& live=out.moving;
    bool close=len2(p-v(0,-3.f))<66.f;
    V4 perforated={1,1,1,2.25f};
    // A standing player sees the boards they are standing on. Preserve
    // overhead cutaways for the upper rail and for a lens below the deck.
    V4 walkway=perforated;
    if(p.z>=c::deck-.091f&&camera.eye.z>=c::deck+.028f)
        walkway.w=2.21875f;
    live.add(a.base,matrix_identity_float4x4,walkway);
    V cab=c::lift+Z*(movie.level*c::deck);
    live.add(a.hoist,trans(cab),perforated);
    for(int d:{-1,1}){
        V q=V{d*.351f,-.217f,.0f}+cab;
        float length=2.769f-q.z;
        live.add(a.cord,trans(q)*scale(v(1,1,length)));
        live.add(a.pulley,trans(q+Z*length)*rx(movie.level*19.873f*d));
        if(!movie.aboard&&close){
            float t=clamp(.739f+.248f*sinf(4.731f*time));
            live.add(a.bulb,trans(cab+v(d*.313f,.301f,.029f))*scale(t));
        }
    }
    if(!big()&&!movie.aboard&&!movie.upstairs&&!toyHunt&&len2(p-c::lift)<2.73f){
        live.add(a.arrow,trans(cab+v(0,.019f,.26f+.043f*sinf(time*3.17f)))*rz(-viewYaw));
    }
    if(!close&&big()){
        if(movie.pierced<0)live.add(a.screen);
        if(movie.broken<0)live.add(a.stage);
        return;
    }
    float angle=atan2f((c::canvasR+c::canvasL)*.5f-c::lantern.x,c::doorY-c::lantern.y);
    M lens=pose(c::lantern-Z*.151f,angle);
    live.add(a.projector,matrix_identity_float4x4,perforated);
    live.add(a.projectorKit,lens,perforated);
    for(int d:{-1,1})live.add(a.disc,lens*trans(v(-.136f,.152f*d,.232f))*rx(time*2.893f));
    for(int j=0;j<c::cans;j++){
        if(movie.collected[j]>=0&&time-movie.collected[j]>.22f)continue;
        float progress=movie.collected[j]<0?0:smooth(.019f,.221f,time-movie.collected[j]);
        V at=mix(reelPosition(j),mouth(),progress)+Z*(.076f*sinf(pi*progress));
        float age=movie.broken<0?-1.f:time-movie.broken;
        float falling=age<0?0.f:j==2?age:reelRun?age-(j==0?.114f:.327f):-1.f;
        float roll=smooth(.0f,.34f,falling)*(1-smooth(.829f,1.48f,falling));
        if(progress<.997f)live.add(a.reel,trans(at)*ry(.317f+.093f*cosf(time+j)+1.237f*roll)*
                                 rz(-time*1.796f-12.99f*std::max(0.f,falling)*roll)*scale(1-progress));
        if(progress==0&&(onGallery()||(at.z<.167f&&p.z<.43f))){
            out.contact(at-Z*.052f,.084f);
            live.add(scene->fx[Glint],trans(at+Z*.093f)*ry(time)*scale(1.27f+.67f*sinf(j+time*5.38f)));
        }
    }
    float phase=time-movie.pierced;
    bool crossed=(p.y-c::doorY)*(camera.eye.y-c::doorY)<0||movie.aboard;
    V4 tint={1,1,1,crossed?2.25f:1.f};
    // As the player pulls through a real tear, the bottom hem catches.
    // The six horizontal strips fold up to the rail, in pairs. A retreat
    // from the opening pays the cloth back out before the next collision.
    const float draw=movie.breach>=0?smooth(-.037f,.467f,p.y-c::doorY):0.f;
    const float angleZ=draw*1.47f;
    const float drop=cosf(angleZ),step=sinf(angleZ);
    if(movie.pierced<0)live.add(a.screen,matrix_identity_float4x4,tint);
    else for(int i=0;i<c::patches;++i){
        V q=c::at(i);
        if(!movie.lost(i)){
            float shake=.11f*sinf(phase*27)*expf(-phase*7.12f)*smooth(c::deck,c::deck+c::canvasH,c::deck*2+c::canvasH-q.z);
            V top=v(q.x,c::doorY,c::deck+c::canvasH);
            // Vertices shared across a rough tear have different heights
            // from the nominal row. Fold at vertex height on both sides.
            M lift=trans(top)*rx(shake*(1.f-draw))*scale(v(1,1,drop))*trans(-top);
            live.add(a.cloth[i],lift,tint);
            if(draw>0.f)live.back().mark={step*c::dz,top.z,-1.f/c::dz,0.f};
        }else{
            float age=time-movie.strip[i];
            if(movie.strip[i]<=0||age>.73f)continue;
            float t=age/.73f;
            V where=q+v(.129f*sinf(11.37f*age+i),.123f*cosf(i+age*8.416f),-.69f*t)*t;
            where.z=std::max(c::deck+.055f,where.z);
            float u=smooth(.02f,i%3?.42f:.72f,age);
            if(u<.986f){
                where=mix(where,mouth(),u);
                live.add(a.cloth[i],trans(where)*ry(age*(i%2?5.983f:-7.17f))*rx(age*5.29f)*scale(1-u)*trans(-q));
            }
        }
    }
    if(movie.broken<0){
        float fracture=time-movie.cracked;
        if(!movie.hits)live.add(a.stage,matrix_identity_float4x4,walkway);
        else {
            for(int i=0;i<c::parts;i++)
                live.add(a.wood[i],loadedBoard(i,movie,fracture),walkway);
        }
    }else{
        float age=time-movie.broken;
        if(age<2.81f)for(int i=0;i<c::parts;i++){
            bool save=c::kept(i);
            if(save&&movie.fallen>=0)continue;
            float vanish=save?0:smooth(1.391f+.041f*(i%11),2.54f+.021f*(i%11),age);
            if(vanish>=.99f)continue;
            if(i>=int(stageFall.wood.size()))continue;
            auto& piece=stageFall.wood[i];
            M poseAt=piece.age<0?loadedBoard(i,movie,.276f+age):falling(piece,age,vanish);
            if(piece.impact>=0&&piece.center.z<.116f&&out.shadows.size()<18&&i%4==1)
                out.contact(xy(piece.center),.134f*(1-vanish));
            live.add(a.wood[i],poseAt,perforated);
        }
    }
    if(onGallery()&&!movie.aboard){
        Random film{771461u};
        V beam=v(-.531f,c::doorY,c::deck+.589f)-c::lantern;
        for(int i=0;i<47;i++){
            float t=film.rnd(.24f,1.f);
            V speck=c::lantern+beam*t+film.box(.81f*t,.082f,.357f*t);
            speck+=v(.028f*cosf(time*1.73f+i),.0f,.037f*sinf(time*.73f+i));
            live.add(scene->fx[Dust],trans(speck)*scale(.242f+.341f*t));
        }
    }
}
}
