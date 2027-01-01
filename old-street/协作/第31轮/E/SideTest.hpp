using namespace optics;
namespace sideCheck {
struct View{
    int any=0,black=0,cover=0,strap=0,stamp=0,pins=0,lens=0,foot=0,strut=0,head=0,bellows=0;
    Span gripY,gripX;
    void show()const{
        printf(" n%d blank%.1f%% leather%.1f%% grip%d(%.0fx%.0fpx) stamp%d screw%d journals%d stay%d folds%d glass%d chrome%d",
           any,100.f*black/any,100.f*cover/any,strap,strap?gripX.size():0.f,strap?gripY.size():0.f,stamp,pins,head,strut,bellows,lens,foot);
    }
};
View scan(Geometry& geo,const Draws& list,const Camera& c){
    View v;
    auto& r=geo.scene.rig[int(cameraForm)];
    firstHits(geo,list,c,[&](const Hit& h,const Vertex& p,float x,float y){
        ++v.any;
        unsigned col=colorOf(p);
        if(h.id==r.base){
            if(col==0x28312f&&fabsf(p.p.x)>.4f)++v.black;
            if(col==0xdcb572&&p.p.y>.09f&&p.p.z<.57f)++v.strut;
            if(col==0xc9bdac&&p.p.z>.71f)++v.foot;
            if(col==0x46191e||col==0x802831)++v.bellows;
            if(kindOf(p)==Glass)++v.lens;
        }
        if(h.id==r.chin){
            if(col==0x71342f||col==0x482324||col==0x99533a||col==0x99472d)++v.cover;
            if(col==0x99472d){v.strap++;v.gripX.add(x);v.gripY.add(y);}
            if(col==0x99533a&&p.p.z<.38f&&p.p.z>.22f&&fabsf(p.p.y+.149f)<.082f)++v.stamp;
            if(col==0x976437||col==0xc79d68||col==0x44291e)(p.p.y<.082f?v.pins:v.head)++;
        }
    });
    return v;
}
void measure(Baseline& a,Reworked& b){
    Geometry g(a),h(b);
    Follow f;std::ifstream in("views.txt");
    while(f.read(in)){
        float az=f.name=="slide2835"?-90.f:f.name=="turn2799"?-17.6f:f.name=="face77"?123.f:f.name=="five5922"?180.f:0.f;
        bool fold=f.name=="mouseFold26";
        Camera c=station(f,az,f.name=="face77"?.573f:.534f);
        M root=fold?scale(v(.575f,.908f,.474f)):matrix_identity_float4x4;
        auto x=cameraPose(a,fold?.78f:0,0,0,f.time,root),y=cameraPose(b,fold?.78f:0,0,0,f.time,root);
        printf("%s %.1f original",f.name.c_str(),az);scan(g,x,c).show();
        printf("\n%s %.1f reworked",f.name.c_str(),az);scan(h,y,c).show();
        printf(" area%.3f\n",projected(b,y,c)/projected(a,x,c));
    }
    Span ratio;
    for(float jaw:{0.f,.5f,1.f}){
        auto x=cameraPose(a,jaw),y=cameraPose(b,jaw);
        printf("JAW %.2f",jaw);
        for(float angle:{0.f,45.f,-45.f}){
            Camera c=checkView(angle,17);
            int old=screen(g,x,c),now=screen(h,y,c);
            printf(" plate%+.0f=%d/%d",angle,old,now);
            assert(old==now);
        }
        puts("");
        for(float angle:{90.f,-90.f,120.f,-120.f,180.f}){
            Camera c=checkView(angle,9);
            auto v=scan(h,y,c);printf("  %+.0f",angle);v.show();puts("");
        }
        for(int i=-8;i<=8;i++)for(float pitch:{0.f,18.f,32.f}){
            Camera c=checkView(i*22.5f,pitch);
            ratio.add(projected(b,y,c)/projected(a,x,c));
        }
    }
    printf("PROJECTED %d orientations unoccluded area ratio %.3f..%.3f\n",3*17*3,ratio.lo,ratio.hi);
}
}
int main(){
    setbuf(stdout,nullptr);
    Baseline a{};Reworked b{};
    invariant(a,b,true);sideCheck::measure(a,b);
}
