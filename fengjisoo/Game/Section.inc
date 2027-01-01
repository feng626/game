// Fill the cross section of a closed part (including hollow box walls, timber and fruit).
// Joining by position handles duplicated vertices from separate UV islands. Thin, open
// cards (e.g. foliage and printed lettering) intentionally have no solid cross section.
void seal(const Mesh& mesh,int axis,int plane){
    const V normal=unit(normals[axis]);
    const int u=(axis+1)%3,w=(axis+2)%3;
    const float depth=levels[axis][plane];
    const float tolerance=std::max(.000002f,len(b.size())*1.5e-6f);
    const float inv=1.f/tolerance;
    struct Node{V point;int links[2]={-1,-1},degree=0;bool used=false;};
    struct Link{int a,b;uint32_t color,material;};
    std::vector<Node> nodes;
    std::vector<Link> links;
    std::unordered_map<int64_t,int> hashes;
    auto index=[&](V point){
        int x=int(roundf((point[u]-b.l[u])*inv)),y=int(roundf((point[w]-b.l[w])*inv));
        int64_t id=int64_t(y)*1048576+x;
        auto [it,added]=hashes.emplace(id,int(nodes.size()));
        if(added)nodes.push_back({point});
        return it->second;
    };
    for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i+=3){
        const Vertex *vtx[3]={&world.vertices[world.indices[i]],&world.vertices[world.indices[i+1]],&world.vertices[world.indices[i+2]]};
        uint32_t kind=vtx[0]->params&255;
        if(kind==RoomPrint||kind==HandPaint||kind==Canopy||kind==Leaf||kind==Glow||kind==Twinkle||kind==Lamp)continue;
        float d[]={projection(*vtx[0],normals[axis])-depth,projection(*vtx[1],normals[axis])-depth,projection(*vtx[2],normals[axis])-depth};
        if((d[0]<0)==(d[1]<0)&&(d[0]<0)==(d[2]<0))continue;
        int points[3]={},n=0;
        for(int a=0;a<3;a++){
            int c=(a+1)%3;
            if((d[a]<0)==(d[c]<0))continue;
            int k=d[a]<0?a:c,l=k==a?c:a;
            V q=mix(position(*vtx[k]),position(*vtx[l]),clamp(d[k]/(d[k]-d[l])));
            points[n++]=index(q);
        }
        if(n!=2||points[0]==points[1])continue;
        Node& a=nodes[points[0]];Node& c=nodes[points[1]];
        if(a.degree>1||c.degree>1)continue;
        c.links[c.degree++]=a.links[a.degree++]=int(links.size());
        links.push_back({points[0],points[1],vtx[0]->color&0xffffffu,kind});
    }
    // Caps are inset slightly on both halves. Re-slicing the cap triangles through the
    // same splitter makes the adjoining cut faces meet precisely at cross-cuts.
    std::vector<V> polygon;
    std::vector<unsigned> rim,inner;
    for(int i=0;i<int(nodes.size());i++){
        if(nodes[i].degree!=2||nodes[i].used)continue;
        int current=i,last=-1;polygon.clear();
        while(nodes[current].degree==2&&!nodes[current].used){
            auto& p=nodes[current];
            polygon.push_back(p.point);p.used=true;
            last=p.links[p.links[0]==last?1:0];
            auto& e=links[last];current=e.a==current?e.b:e.a;
        }
        if(current!=i||polygon.size()<3)continue;
        auto& edge=links[last];
        V mean=O;for(auto& a:polygon)mean+=a;
        mean/=float(polygon.size());
        Mat face;
        float coreLight=.97f,rimLight=.82f;
        bool fruit=edge.material==Skin,green=(edge.color>>16)<((edge.color>>8)&255);
        if(fruit)face=Mat(green?0xee4938:0xffa22e,Skin,.234,.68);
        else if(edge.material==Brick||edge.material==Plaster||edge.material==Paving||edge.material==Roof)
            face=stone(edge.material==Brick?0x9c6650:0xbeaa8f,.86);
        else if(edge.material==Timber||edge.material==Jade||edge.material==Boards||edge.material==Peeling){
            // A pale split retains a little of the board's stain. A dark
            // edge at the paint line separates torn fibres from the skin.
            face=wood(blend(0xe6b477,edge.color,.154f),.327f).rotUV();
            rimLight=.764f;
        }else if(edge.material==Bark)face=wood(0xd59f69,.41f).rotUV();
        else if(edge.material==Glaze){
            face=Mat(blend(0xf8deb2,edge.color,.161f),Chalk,.172f,.82f);
            rimLight=.742f;
        }else if(edge.material==Enamel||edge.material==BrightMetal||edge.material==WornSteel){
            // Fresh burr on the outside, oxidised metal at the core. Keep
            // the cap's material class distinct from the intact enamel.
            face=Mat(blend(0xcdc7b8,edge.color,.291f),WornSteel,.221f,.404f,.664f);
            coreLight=.643f;rimLight=.99f;
        }else if(edge.material==Glass)face=Mat(0x598289,Glass,.46f);
        else face=Mat(blend(edge.color,0x4a4640,.35),WornSteel,.441f,.59,.45);
        if(residence){
            if(face.kind==Paving){
                face=Mat(blend(edge.material==Brick?0xbc7350:0xe0ba8a,edge.color,.185f),SplitBrick,.946f,.86f);
                rimLight=.765f;
            }else if(face.kind==Timber)face=Mat(face.col,SplitFibre,.642f,.81f).rotUV();
            else if(face.kind==Glass)face=Mat(0x9fc1be,SplitGlaze,.32f,.311f,.31f);
        }
        for(int side:{-1,1}){
            V n=normal*side;
            V pad=n*std::max(4.6e-6f,tolerance*2.71f);
            auto push=[&](V p,Mat mat,float ao){
                p-=pad;
                return world.vertex(p,n,world.flat(p,n),mat,ao);
            };
            uint32_t center=push(mean,face,coreLight);rim.clear();inner.clear();
            for(V p:polygon){
                if(fruit){
                    Mat rind(green?0xdde09b:0xffefb0,Glaze,.196,.64);
                    rim.push_back(push(p,rind,.95f));
                    inner.push_back(push(mix(p,mean,.129f),face,.99f));
                }else rim.push_back(push(p,face,rimLight));
            }
            auto tri=[&](unsigned a,unsigned c,unsigned d){split({{a,c,d},3},0,0);};
            for(size_t a=0;a<rim.size();a++){
                size_t c=(a+1)%rim.size();
                if(fruit){
                    tri(rim[a],rim[c],inner[a]);tri(rim[c],inner[c],inner[a]);
                    tri(center,inner[a],inner[c]);
                }else tri(center,rim[a],rim[c]);
            }
        }
    }
}
