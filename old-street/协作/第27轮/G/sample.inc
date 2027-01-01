#include "closest.inc"
V touch(const Fixture *scene,int id,V start){
    V best=start;float err=1.e24f;
    #include "skin.inc"
    surface(id,matrix_identity_float4x4);
    return best;
}
uint32_t bite(const CutPattern& cut,V target,M base){
    Site s{};s.kind=K::Sign;s.scale=1;
    State state{};const auto& spec=goods(s.kind);
    state.hp=spec.hp-1;

    #include "score.inc"
    assert(std::popcount(state.removed)==1);
    return state.removed;
}
struct Samples{
    V contacts[2][585];
    uint32_t bits[2][585];
};
Samples samples[2];
void inspect(const Fixture& scene,const Result& r,V foot,int id,bool candidate){
    CutPattern cut;cut.groups=4;cut.full=0xf;
    M base=trans(foot),inv=simd_inverse(base);
    for(int k:r.order){
        CutPiece f{};f.bit=1u<<cut.fragments.size();
        f.pivot=pt(inv,r.bounds[k].center());f.radius=r.radius[k];
        f.bounds.l=pt(inv,r.bounds[k].l);f.bounds.h=pt(inv,r.bounds[k].h);
        cut.fragments.push_back(f);
    }
    for(int rear:{0,1}){
        int n=0,changes=0;float maxShift=0;
        for(int i=-7;i<=7;i++)for(int j=-6;j<=6;j++)for(float gap:{.072f,.105f,.15f}){
            V q=foot+v(i*.048f,rear?gap:-gap,1.844f+j*.043f);
            V hit=touch(&scene,id,q);uint32_t mask=bite(cut,hit,base);
            samples[candidate].contacts[rear][n]=hit;samples[candidate].bits[rear][n]=mask;
            if(candidate){
                auto previous=samples[0].contacts[rear][n];
                auto old=samples[0].bits[rear][n];
                assert(old==bite(cut,previous,base));
                maxShift=std::max(maxShift,len(hit-previous));
                if(mask!=old){
                    if(changes<5){
                        fprintf(stderr,"  mismatch %x -> %x ",old,mask);show(q-foot);show(previous-foot);show(hit-foot);fputc('\n',stderr);
                    }
                    ++changes;
                }
            }
            ++n;
        }
        assert(n==585&&changes==0);
        if(candidate)fprintf(stderr,"  %s first hit: %d/%d same one-slot mask incl. new surface. Max contact change %.6f m\n",rear?"back":"front",n-changes,n,maxShift);
    }
}
