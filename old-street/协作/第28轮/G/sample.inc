// Isolate one contact query and the first hit on a level, full-size house.
// Inputs are local-space probes at three standoffs, not simulated gameplay.
#include "closest.inc"
V touch(const Fixture *scene,int id,V start){
    V best=start;float err=1.e24f;
    #include "skin.inc"
    surface(id,matrix_identity_float4x4);
    return best;
}
CutPattern pattern(const Report& r){
    CutPattern cut;cut.groups=18;cut.full=0x3ffff;
    for(int k:r.order){
        CutPiece f{};f.bit=1u<<cut.fragments.size();f.pivot=r.bounds[k].center();
        f.bounds=r.bounds[k];f.radius=r.radius[k];
        cut.fragments.push_back(f);
    }
    return cut;
}
uint32_t bite(const CutPattern& cut,V target){
    Site s{};s.kind=K::Home;s.scale=1;
    State state{};const auto& spec=goods(s.kind);
    state.hp=spec.hp-1;
    M base=matrix_identity_float4x4;
    #include "score.inc"
    assert(std::popcount(state.removed)==3);
    return state.removed;
}
void impacts(const Fixture& a,const Fixture& b,const Report& x,const Report& y,int id){
    auto before=pattern(x),after=pattern(y);
    for(int j:{0,1}){
        int tests=0,changes=0;float worst=0;
        for(int u=-7;u<=7;u++)for(int v0=-6;v0<=6;v0++)for(float gap:{.11f,.21f,.32f}){
            float z=1.69f+.11f*v0;
            V p=j==0?v(-2.1f+.10f*u,3.11f+gap,z):v(-3.33f-gap,1.9533333f+.10f*u,z);
            V old=touch(&a,id,p),edited=touch(&b,id,p);
            worst=std::max(worst,len(old-edited));
            auto mask=bite(before,old);auto newMask=bite(after,edited);
            // Same target must always remove the same slots, no tolerance.
            assert(mask==bite(after,old)&&newMask==bite(before,edited));
            if(mask!=newMask){
                if(changes<10){fprintf(stderr,"  impact mismatch on side %d %05x -> %05x ",j+2,mask,newMask);show(p);show(old);show(edited);fputc('\n',stderr);}
                changes++;
            }
            tests++;
        }
        assert(changes==0);
        fprintf(stderr,"  side %d first hit %d/%d same 3-slot mask incl. new skin. Max target shift %.5f m\n",j+2,tests-changes,tests,worst);
    }
}
