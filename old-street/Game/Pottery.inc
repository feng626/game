// Included once by Remains.cpp. The original glazed profiles, handle and
// flower colours follow Decor.cpp. Four immutable meshes share the same
// transient CutDraw path as the door splinters. They never enter Scene.
namespace alley {
namespace kiln {
constexpr float fade=6.31f,life=7.14f,pull=.204f;
enum Shape { Lip, Foot, Handle, Flower };
constexpr V pivot[]={{.121f,0,.176f},{.101f,0,.068f},{.097f,0,.235f},{.078f,0,.183f}};
V polar(float a){return v(cosf(a),sinf(a));}
V point(const Vertex& p){return v(p.p.x,p.p.y,p.p.z);}

// In each row the outer and inner radii share the same broken edge.
// Join the edges along their entire thickness, including the two torn ends.
template<size_t N,class Slice>
void band(Builder& b,int steps,float half,const std::array<Mat,N>& coat,
          Mat inner,Mat top,Mat bottom,Mat fracture,Slice section){
    struct Sample{V out[N+1],in[N+1];};
    Sample a{};
    for(int i=0;i<=steps;++i){
        auto row=section(i);
        Sample d{};
        const float angle=half*(2.f*i/steps-1);
        for(size_t k=0;k<=N;++k){
            // Stagger both exposed ends, never the undamaged arc in between.
            float chip=(i==0||i==steps)?(.041f*float((3*k+5*i)%5)-.082f):0.f;
            V n=polar(angle+chip);
            d.out[k]=n*row[k].x+Z*row[k].z;
            d.in[k]=n*row[k].y+Z*row[k].z;
        }
        for(size_t k=0;k<N;++k){
            if(i){
                b.quad(a.out[k],d.out[k],d.out[k+1],a.out[k+1],coat[k]);
                b.quad(a.in[k+1],d.in[k+1],d.in[k],a.in[k],inner);
            }
            if(i==0)b.quad(d.out[k],d.out[k+1],d.in[k+1],d.in[k],fracture);
            if(i==steps)b.quad(d.in[k],d.in[k+1],d.out[k+1],d.out[k],fracture);
        }
        if(i){
            b.quad(a.out[N],d.out[N],d.in[N],a.in[N],top);
            b.quad(a.in[0],d.in[0],d.out[0],a.out[0],bottom);
        }
        a=d;
    }
}

void pot(Builder& b,bool lip){
    const Mat clay(0xb96b42,Paving,.4f),soot(0x78422e,Grit,.23f,.87f);
    const Mat cut(0xf1b078,Grit,.18f,.88f);
    if(lip){
        // Seven of the original twenty facets. The heavy rolled edge follows
        // the pot; the descending crack across its belly has two deep bites.
        band(b,7,7*pi/20,std::array{clay,clay.tint(.87f),clay},
             soot,clay.tint(1.17f),cut,cut,[](int i){
            constexpr float height[]={.138f,.151f,.093f,.108f,.068f,.123f,.119f,.176f};
            float h=height[i],r=.104f+.055f*(h/.216f);
            return std::array{v(r,r-.014f,h),v(.159f,.138f,.216f),
                              v(.17f,.142f,.218f),v(.173f,.142f,.247f)};
        });
    }else{
        band(b,5,5*pi/20,std::array{clay.tint(.78f),clay},soot,cut,clay.tint(.81f),cut,[](int i){
            constexpr float height[]={.059f,.111f,.087f,.154f,.125f,.078f};
            float h=height[i],r=.104f+.055f*(h/.216f);
            return std::array{v(.104f,.073f,0),v(.108f,.09f,.016f),v(r,r-.016f,h)};
        });
    }
}

// Lay the painted sprig directly along the curved shell, not on a decal
// plane hovering in front of it. This sector is turned to the original -Y.
void print(Builder& b){
    auto ink=[](float u,float z){return polar(u/.088f)*.0891f+Z*z;};
    for(int side:{-1,1}){
        V a=ink(-.026f,.122f);
        V p=side<0?a:ink(-.006f,.162f),q=ink(side*.034f,side<0?.157f:.188f);
        b.tri(p,q,p+Z*.021f,Mat(side<0?0x406132:0x738036),X);
    }
    auto blossom=[&](float u,float z,float r,int col){
        V center=ink(u,z)+X*.0006f;
        for(int j=0;j<7;++j){
            float a=tau*j/7;
            auto petal=[&](float angle,float distance){
                return ink(u+cosf(angle)*distance*r,z+sinf(angle)*distance*r)+X*.0006f;
            };
            V p=petal(a-.428f,.49f),q=petal(a,.99f),s=petal(a+.428f,.49f);
            b.quad(p,q,s,center,Mat(col),unit(center-Z*z));
        }
        b.rod(center,center+X*.0018f,r*.24f,Mat(0xf9bf42),7,-1,true);
    };
    blossom(0,.229f,.041f,0xdd321f);
    blossom(.027f,.154f,.024f,0xf27538);
}

void flask(Builder& b,bool grip){
    const Mat ivory=lacquer(0xfbe1ac),red=lacquer(0xc6331e);
    const Mat lining=steel(0x817267,.63f),split(0xffedbd,Chalk,.17f,.77f);
    if(grip){
        band(b,6,.547f,std::array{ivory,brass(0xcf8552),ivory,red,red,red},
             lining,split,split,split,[](int i){
            constexpr float low[]={.186f,.133f,.097f,.085f,.116f,.14f,.116f};
            return std::array{v(.088f,.078f,low[i]),v(.0885f,.078f,.329f),
                    v(.0885f,.078f,.333f),v(.088f,.078f,.339f),
                    v(.097f,.081f,.355f),v(.097f,.081f,.364f),v(.082f,.072f,.379f)};
        });
        b.line({v(.084f,0,.32f),v(.134f,0,.313f),v(.14f,0,.292f),
                v(.139f,0,.159f),v(.087f,0,.128f)},.013f,red,8);
    }else{
        band(b,10,.946f,std::array{red,red,brass(0xcf8552),ivory},
             lining,split,red,split,[](int i){
            constexpr float top[]={.143f,.219f,.215f,.271f,.301f,.294f,
                                   .266f,.289f,.207f,.229f,.175f};
            return std::array{v(.096f,.079f,.008f),v(.097f,.079f,.026f),
                   v(.09f,.077f,.036f),v(.088f,.077f,.041f),v(.088f,.077f,top[i])};
        });
        print(b);
    }
}
const CarvingPtr& shape(int k){
    static const auto models=[]{
        std::array<CarvingPtr,4> result;
        for(int i=0;i<4;++i){
            Builder b;b.begin();
            b.at(-pivot[i],[&]{if(i<=Foot)pot(b,i==Lip);else flask(b,i==Handle);});
            auto t=std::make_shared<Carving>();
            t->points=std::move(b.vertices);
            t->triangles=std::move(b.indices);
            t->bounds=b.pending.bounds;
            result[i]=std::move(t);
        }
        return result;
    }();
    return models[k];
}

// Fall about the part's own centre. The handle lands on its side. The
// rolled clay edge rocks inside up; the painted face lies outside up.
M attitude(int k,float angle,float tilt,float u){
    M roll=k==Handle?ry(-.18f*u)*rx(pi*.5f*u):
        ry((k==Lip?1.36f:k==Foot?-1.18f:-1.52f)*u);
    return rx(tilt)*rz(angle)*roll;
}
V landing(V q,V base,float radius){
    float lift=.003f;
    if(base.y<0&&fabsf(base.x)<shopHalf&&base.y>backWall){
        q.x=clamp(q.x,-shopHalf+radius+.04f,shopHalf-radius-.04f);
        q.y=clamp(q.y,backWall+radius+.04f,-radius-.086f);
        lift=.001f;
    }else if(base.y>0&&base.y<19.5f&&fabsf(base.x)>3.331f&&fabsf(base.x)<5.f){
        // Sloping walk in Street.cpp, inside the raised kerb and shop wall.
        q.x=copysignf(clamp(fabsf(q.x),3.452f+radius,fabsf(base.x)+.54f-radius),base.x);
        lift=.106f*darkroom::apron(q.x,q.y);
    }else if(q.y>25.f&&q.y<60.48f){
        // Keep the whole shell on one side of the kerb. At a drain,
        // leave the 21 cm grille clear instead of hovering above its gap.
        float x=fabsf(q.x);
        if(x<3.99f){
            float limit=3.894f;
            if(q.y<57.6f&&fabsf(remainderf(q.y-25.34f,3.96f))<.251f+radius)limit=3.688f;
            q.x=copysignf(std::min(x,limit-radius),q.x);
        }else q.x=copysignf(std::max(x,4.175f+radius),q.x);
    }
    return road(q.x,q.y,lift);
}
}
void Potsherds::crack(const Game& g,int j,V contact,bool secondary){
    using namespace kiln;
    const auto& site=g.scene->sites[j];
    if(site.kind!=K::Pot&&site.kind!=K::Flask)return;
    if(g.size>5.81f||len2(xy(g.p-g.town[j].pos))>25.f)return;
    // Reserve one slot for direct bites. A rush through a row of pots never
    // makes a fresh shard pop away under the player to make room for another.
    Pair* slot=nullptr;
    for(int i=0;i<int(pairs.size())-int(secondary);++i){
        auto& pair=pairs[i];
        auto gone=[&](float t){return t>=0&&g.time-t>=pull;};
        if(g.time-pair.born>=life+.028f||(gone(pair.part[0].taken)&&gone(pair.part[1].taken))){
            slot=&pair;break;
        }
    }
    if(!slot)return;
    bool pot=site.kind==K::Pot;
    M root=g.lotRoot(j);
    if(site.group>=0){
        // link() stores a collision envelope, not the artist's pose.
        const auto& list=g.scene->groups[site.group];
        int mesh=pot?g.scene->treePot:g.scene->thermos;
        auto it=std::find_if(list.begin(),list.end(),[=](const Draw& d){return d.mesh==mesh;});
        if(it==list.end())return;
        root=it->transform;
    }
    Pair& pair=*slot;
    pair={};pair.born=g.time;pair.first=pot?Lip:Handle;
    pair.scale=len(vec(root,X));
    V base=pt(root);
    pair.tilt=site.group>=0?0.f:descent(base.y);
    V bite=xy(contact-base);
    if(len2(bite)<.0001f)bite=xy(g.p-base);
    V side=len2(bite)<.0001f?across(g.yaw):unit(crossp(Z,bite));
    if(fabsf(base.x)>3.4f&&base.y>0&&base.y<19.5f&&fabsf(side.y)<.56f)
        side=unit(side+Y*copysignf(.83f,side.y));
    // The two flask pieces are fixed to the actual grip and sprig. Choose
    // the nearer of the two parting directions for the grip.
    if(!pot&&dotp(vec(root,X+Y),side)<0)side=-side;
    V local=vec(simd_inverse(root),side);
    float seam=atan2f(local.y,local.x);
    for(int i=0;i<2;++i){
        int k=pair.first+i;
        Piece& f=pair.part[i];
        M origin=root*rz(pot?seam+pi*i:-pi*.5f*i);
        f.from=pt(origin,pivot[k]);
        V normal=vec(rx(-pair.tilt)*origin,X);
        f.angle=atan2f(normal.y,normal.x);
        float sign=i?-1.f:1.f;
        float distance=(pot?.259f:.211f)*pair.scale;
        f.twist=sign*(i?.623f:.398f)*(g.relaxed?.44f:1.f);
        f.flight=(i?.324f:.359f)*sqrtf(pair.scale);
        V landingPoint=base+side*(distance*sign)+Y*(.042f*pair.scale);
        // Find the exact lowest vertex once. There is no per-frame mesh scan
        // or new collision object, including on the 1 in 4 downhill grade.
        float radius=0,low=1;
        M spun=attitude(k,f.angle+f.twist,0,1);
        for(const auto& vert:shape(k)->points){
            V q=vec(spun,point(vert))*pair.scale;
            low=std::min(low,q.z);radius=std::max(radius,fabsf(q.x));
        }
        f.rest=landing(landingPoint,base,radius+.004f);
        float slope=descent(f.rest.y);
        f.support=-low/cosf(slope);
        f.settled=trans(f.rest+Z*f.support)*rx(slope)*spun*scale(pair.scale);
    }
}
void Potsherds::draw(const Game& g,Shot& shot)const{
    using namespace kiln;
    for(const auto& pair:pairs){
        float age=g.time-pair.born-.028f;
        if(age<0||age>=life)continue;
        for(int i=0;i<2;++i){
            const Piece& f=pair.part[i];
            int k=pair.first+i;
            float elapsed=g.time-f.taken;
            if(f.taken>=0&&elapsed>=pull)continue;
            V delta=f.rest-g.camera.eye;
            if(dotp(delta,g.camera.forward)<-1.f)continue;
            // Pulling the camera back must not hide a shard still within
            // biting distance. The full reach bounds even a wound-up tap.
            if(len2(delta)>169.f&&f.taken<0){
                if(g.size>5.81f)continue;
                float span=g.size*power(g.body).reach+.037f+.31f*pair.scale;
                if(len2(xy(f.rest-g.p))>span*span)continue;
            }
            if(f.taken<0&&age>=f.flight+.094f&&age<fade){
                shot.carvings.push_back({shape(k),f.settled});
                continue;
            }
            float t=clamp(age/f.flight),u=smooth(0.f,1.f,t);
            float shrink=1-smooth(fade,life,age);
            float tilt=mix(pair.tilt,descent(f.rest.y),u);
            V center=f.rest+Z*(f.support*shrink);
            if(t<1){
                float lift=(g.relaxed?.031f:.086f)*pair.scale;
                V arc=mix(f.from,center,t*(1.56f-.56f*t));
                arc.z=mix(f.from.z,center.z,t*t)+4*lift*t*(1-t);
                center=arc;
            }else if(!g.relaxed&&age-f.flight<.094f){
                float bounce=(age-f.flight)/.094f;
                center.z+=pair.scale*(i?.041f:.067f)*bounce*(1-bounce);
            }
            float swallowed=f.taken<0?0.f:smooth(0.f,pull,elapsed);
            if(swallowed>0){
                center=mix(center,g.mouth(),swallowed);
                center.z+=.112f*pair.scale*sinf(pi*swallowed);
                shrink*=1-swallowed;
            }
            if(shrink<.015f)continue;
            M orient=attitude(k,f.angle+f.twist*(u+swallowed),tilt,u);
            shot.carvings.push_back({shape(k),trans(center)*orient*scale(pair.scale*shrink)});
        }
    }
}
bool Potsherds::pick(const Game& g,float reach,bool (*open)(const Game&,V),V& contact){
    using namespace kiln;
    if(!open||g.size>5.81f)return false;
    Piece* best=nullptr;float minDist=1.e9f;
    V jaw=g.mouth(),forward=heading(g.yaw),side=across(g.yaw);
    float width=clamp(.164f*g.size,.092f,.385f);
    float front=std::max(.018f,dotp(jaw-g.p,forward)*.51f);
    for(auto& pair:pairs){
        float age=g.time-pair.born-.028f;
        if(age<0||age>=fade)continue;
        for(int i=0;i<2;++i){
            auto& f=pair.part[i];
            if(f.taken>=0||age<f.flight+.094f)continue;
            float span=reach+.31f*pair.scale;
            if(len2(xy(f.rest-g.p))>span*span)continue;
            int k=pair.first+i;
            // A handle is hollow. Require a real point on its ring or shell
            // in the jaw, not just the pivot or the box around the handle.
            V candidate=O;float nearest=minDist;
            for(const auto& vertex:shape(k)->points){
                V q=pt(f.settled,point(vertex));
                V d=xy(q-g.p);
                if(dotp(d,forward)<front||fabsf(dotp(d,side))>width||len2(d)>reach*reach)continue;
                float foot=g.p.z+ground(q.y)-ground(g.p.y);
                if(q.z<foot-.083f||q.z>foot+.372f*g.size+.043f)continue;
                float dist=len2(xy(q-jaw));
                if(dist<nearest){nearest=dist;candidate=q;}
            }
            if(nearest>=minDist||!open(g,candidate))continue;
            minDist=nearest;contact=candidate;best=&f;
        }
    }
    if(!best)return false;
    best->taken=g.time;
    return true;
}
}
