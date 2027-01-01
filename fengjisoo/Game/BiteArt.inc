// Only the live player's fittings use these meshes. Building them at the
// end keeps the lot, shard and saved damage ranges in their original order.
void Scene::biteArt(){
    const Mat porcelain(0xffeac9,Glaze,.87f,.295f,.055f);
    const Mat bushing=brass(0xc88a46);
    const Mat gasket=tire(0x402b2c);
    const Mat lacquered(0xb73e2c,Enamel,.71f,.39f,.19f);
    // A clockmaker's shutter with a revolving pupil. Its normal is +Y.
    // The dark socket remains on the housing during a blink.
    eyeCup=model([&]{
        at(rx(-pi*.5f),[&]{
            spin(O,{{0,-.72f},{.69f,-.68f},{.95f,-.46f},{1.034f,-.21f},
                    {1.049f,-.071f},{.975f,.093f}},gasket,18);
            spin(O,{{1.036f,-.18f},{1.084f,-.137f},{1.079f,.035f},
                    {1.036f,.124f},{.961f,.149f}},bushing,18);
            spin(O,{{1,.073f},{.966f,.2588f},{.866f,.5f},{.7071f,.7071f},
                    {.5f,.866f},{.2588f,.966f},{0,1}},porcelain,18);
        });
    });
    eyeDot=model([&]{
        at(rx(-pi*.5f),[&]{
            spin(O,{{.647f,.742f},{.633f,.804f},{.511f,.894f}},
                 Mat(0x17515a,Glaze,.44f,.23f,.18f),18);
            spin(O,{{.522f,.879f},{.477f,.94f},{.293f,1.012f},{0,1.045f}},
                 Mat(0x181822,Glaze,.44f,.192f,.16f),18);
        });
        ball(v(-.224f,.974f,.249f),v(.157f,.065f,.157f),Mat(0xfff6d6,Lamp),9,5);
        ball(v(.237f,.98f,-.126f),v(.065f,.063f,.062f),porcelain,6,4);
    });
    eyeLid=model([&]{
        // Rotate the whole curved shutter over the glass, including its
        // brass leading edge. It clears even the moving pair of catchlights.
        constexpr int width=12,steps=10;
        for(int j=0;j<=steps;++j){
            float a=j*3.09f/steps;
            for(int i=0;i<=width;++i){
                float s=(i/float(width)-.5f)*pi;
                V n=v(sinf(s),cosf(s)*cosf(a),cosf(s)*sinf(a));
                uint32_t k=vertex(n*1.136f,n,uv(a,s),lacquered,.91f+.09f*sinf(a));
                if(i&&j)quadI(k-width-2,k-1,k,k-width-1);
            }
        }
        for(int i=0;i<width;++i){
            float x=(i/float(width)-.5f)*pi;
            V a=v(sinf(x),cosf(x)),b=v(sinf(x+pi/width),cosf(x+pi/width));
            quad(a*1.16f,b*1.16f,b*1.071f,a*1.071f,bushing,-Z);
            quad(b*1.16f,a*1.16f,a*1.137f+Z*.068f,b*1.137f+Z*.068f,
                 bushing,unit(a+b-Z*.25f));
        }
    });
    // The same translucent-looking bead is stretched along its own flight
    // vector, then an asymmetric wet footprint takes over on the ground.
    const Mat pulp(0xffaf38,Glaze,.23f,.17f,.09f);
    biteDrop=model([&]{
        spin(O,{{0,-1.19f},{.514f,-.794f},{.873f,-.186f},{1,.237f},
                {.862f,.674f},{.52f,.941f},{0,1.036f}},pulp,8);
        ball(v(-.51f,-.692f,.426f),v(.132f,.174f,.242f),Mat(0xffe5ac,Glaze),6,4);
    });
    biteDrip=model([&]{
        for(int i=0;i<=13;++i){
            float t=tau*i/13.f;
            V n=v(sinf(t),cosf(t));
            V edge=n*(.9f+.073f*cosf(3*t)+.06f*sinf(5*t));
            uint32_t k=vertex(edge,n+Z,edge.xy,pulp,.81f);
            vertex(edge*.801f+Z*.072f,n*.31f+Z,edge.xy*.801f,pulp);
            vertex(Z*.091f,Z,uv(0,0),pulp);
            if(i){quadI(k-3,k-2,k+1,k);triI(k-2,k-1,k+1);}
        }
        ball(v(.861f,-.679f,.053f),v(.224f,.152f,.076f),pulp,7,4);
    });
    // A curved, tapered brass swarf. It can curl out on both sides of a
    // shell exchange without a billboard or a transparent render pass.
    biteStreak=model([&]{
        const Mat hot(0xffdf91,Glaze,.61f,.286f,.21f);
        const Mat edge(0xe98836,BrightMetal,.76f,.35f,.38f);
        for(int i=0;i<=16;++i){
            float u=i/16.f,a=(u-.5f)*1.657f;
            float w=.001f+.027f*powf(std::max(0.f,sinf(pi*u)),.74f)*(.63f+.69f*u);
            V n=v(cosf(a),sinf(a));
            V p=n+Z*(.24f*u-.066f*cosf(pi*u));
            uint32_t k=vertex(p-n*w-Z*.28f*w,Z-n,uv(u,0),edge);
            vertex(p+Z*w,n*.36f+Z,uv(u,.5f),hot);
            vertex(p+n*w-Z*.28f*w,n-Z*.17f,uv(u,1),edge);
            if(i){
                quadI(k-3,k-2,k+1,k);quadI(k-2,k-1,k+2,k+1);
                quadI(k-1,k-3,k,k+2);
            }
        }
    });
}
