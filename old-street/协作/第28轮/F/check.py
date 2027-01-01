"""Check just the workshop floor. Uses local stills and 00C, 01C, 01N as read-only inputs."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
from os import environ
from subprocess import check_output,Popen,PIPE
from statistics import mean
from itertools import product
from math import cos,sin,atan2,sqrt
import argparse,csv,re
here=Path(__file__).resolve().parent
root=here.parents[2]
base=root/'.work/round17/initial'
file='Game/Workshop.cpp'
def digest(data):return sha256(data).hexdigest()
def readimg(path):
    return check_output(['ffmpeg','-nostdin','-v','error','-hwaccel','none','-threads','1','-filter_threads','1',
              '-i',str(path),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo','pipe:1'])
def direction(name,data):
    def L(i):return .28*data[i]+.55*data[i+1]+.17*data[i+2]
    dx=dy=n=0
    for y in range(70,1976,13):
        for x in range(70,1976,13):
            i=3*(2048*y+x)
            a=L(i)
            dx+=abs(a-L(i+3));dy+=abs(a-L(i+6144));n+=1
    print('%s, %d pixels: |dx| %.3f |dy| %.3f dx/dy %.3f'%(name,n,dx/n,dy/n,dx/dy))
    assert dx>1.5*dy if name=='00C' else dy>1.5*dx
def loop(source):
    s=source[source.index('        // Sample continuous grain'):source.index('        // Crawl-through')]
    p='uint32_t first=uint32_t(vertices.size());'
    assert s.count(p)==1
    return s.replace(p,p+'firsts.push_back(first);')+'\n        patinaState=patina.state;\n'
def check(study,fitted):
    with TemporaryDirectory(dir=here) as tmp:
        env=dict(environ,TMPDIR=tmp,LC_ALL='C',CLANG_MODULE_CACHE_PATH=tmp+'/mod')
        def cmd(args,stdin=b''):return check_output(args,input=stdin,cwd=tmp,env=env)
        original=(base/file).read_bytes()
        assert digest(original)=='8a5a293448cd4bee914d5e5df4ebc5c20772741e737b2a9d90a1b02504c07eaf'
        flags=['clang++','-std=c++20','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-isystem',str(base/'Game')]
        path=Path(tmp)/file
        shaderFile='Assets/Street.metal';metal=Path(tmp)/shaderFile
        path.parent.mkdir();metal.parent.mkdir()
        shaderIn=(base/shaderFile).read_bytes()
        assert digest(shaderIn)=='f05638874f29932f5ee431492d15fab9dbefbef2f0f680406621c6622acd7fc5'
        patch=(here/'改动.patch').read_bytes()
        assert digest(patch)=='b249d98a6ffec3c3ca51413a12199ebc26518f476d336e2c064c17b12ad30852'
        def apply(data,reverse=False):
            cmd(['patch','-s','-p1','-F','0','-R' if reverse else '-f'],data)
        path.write_bytes(original);metal.write_bytes(shaderIn)
        cmd(['git','apply','--no-index','--whitespace=error-all','--check','-'],patch)
        apply(patch)
        candidate=path.read_bytes()
        shaderOut=metal.read_bytes()
        assert digest(candidate)=='9a7325df03e67bbe40ae8d25ee3d484e24f9a300e3e43a2b9be7fc2e100b9eec'
        assert digest(shaderOut)=='fefcd1964b2e890bb83d022de9a945e83964f4365d3b8c39fd067dc9b0de9577'
        cmd(flags+['-fsyntax-only','-x','c++','-'],candidate)
        apply(patch,True)
        assert path.read_bytes()==original and metal.read_bytes()==shaderIn
        print('PASS patch, reverse and single C++ syntax check',digest(patch))
        for word in (b'.sample(',b'.read(',b'dfdx(',b'dfdy(',b'float2 fibres=hn.sample(tri,grainT,1)'):
            assert shaderIn.count(word)==shaderOut.count(word)
        assert b'uint params [[flat]];' in shaderOut
        assert b'strip ? t.yx*float2(-.25f,.54f) : t*float2(5.,1.27)' in shaderOut
        assert b'if(strip)fibres=fibres.yx*float2(-.54f,.25f)' in shaderOut
        assert b'(strip ? .80f : 1.f)-.64f*smoothstep(.00075f,.006f,footprint)' in shaderOut
        # No other Boards geometry uses this edge tag. The old ceiling,
        # moving shop, gallery floor and boats all use default Mat::abrasion.
        sites={p.name for p in (base/'Game').iterdir() if p.suffix in ('.cpp','.hpp','.inc') and re.search(r'\bBoards\b',p.read_text())}
        assert sites=={'Mesh.hpp','Section.inc','Fortune.cpp','MobileShop.cpp',
                       'CinemaArt.cpp','Watercraft.cpp','Workshop.cpp'},sites
        assert candidate.count(b'.edge(1.f)')==1
        # Only test overlapping file hunks in the scratch directory.
        peers=[]
        for role,n,name in [('A',i,file) for i in range(21,25)]+[('F',i,shaderFile) for i in (21,22,23,26)]:
            delta=root/f'协作/第{n:02d}轮/{role}/改动.patch'
            if not delta.is_file():continue
            raw=delta.read_bytes()
            head=('--- a/'+name+'\n+++ b/'+name+'\n').encode()
            piece=raw[raw.index(head):].split(b'\n--- a/')[0].rstrip(b'\n')+b'\n'
            if n==22 and role=='F':
                # Retain D13's cut mask. Only context is adapted in the probe.
                piece=piece.replace(
                   b'     Pixel o;o.hdr=half4(half3(hdr),1);o.aux=half4(half3(n),half(z));return o;',
                   b'     return {half4(half3(hdr),1),half4(half3(n),half(z)),mask};')
            peers.append(piece)
        def stack(items,start):
            path.write_bytes((start/file).read_bytes());metal.write_bytes((start/shaderFile).read_bytes())
            for item in items:apply(item)
            return path.read_bytes(),metal.read_bytes()
        for frozen in [base,root/'.work/round17/view-17g12uzb']:
            if frozen.is_dir():
                assert stack([patch]+peers,frozen)==stack(peers+[patch],frozen)
                print('PASS both orders with',len(peers),'independent file hunks on',frozen.name)
        shader=(base/'Assets/Street.metal').read_text()
        for expr in ['grainT=t*float2(5.,1.27)','c*=mix(.788f,.69f+.55f*stain,grain);',
                     'contrast=1.31f-.29f*smoothWood','smoothstep(.00075f,.006f,footprint)']:
            assert expr in shader
        program=(here/'board.cpp').read_text()
        studyCode=r'''
        print("axial .46",scan(old,mat,p.x,p.y,.46));
        print("scale .39",scan(old,mat,p.x,p.y,.39,.69));
        print("opposite",scan(old,mat,p.x,p.y,1,1,uv(.23f,-.52f)));'''
        program=program.replace('/*OLD*/',loop(original.decode())).replace('/*NEW*/',loop(candidate.decode()))
        program=program.replace('/*STUDY*/',studyCode if study else '')
        fittedCode=''
        if fitted:
            fittedCode=r'''
    struct Region{const char* name;float x,y;int zone;V2 quad[5][4];};
    const Region areas[]={''' + ','.join('{"%s",%.6ff,%.6ff,%d,{'%q[:4]+','.join(
              '{'+','.join('uv(%.6ff,%.6ff)'%pt for pt in quad)+'}' for quad in q[-1])+'}}' for q in fitted) + r'''};
    for(auto &p:areas){
        auto a=scan(old,mat,p.x,p.y,1,1,uv(0,0),p.zone);
        auto b=scan(candidate,mat,p.x,p.y,1,1,uv(0,0),p.zone);
        assert(b.x/b.y>a.x/a.y && b.side<a.side && b.xMove<a.xMove && b.yMove<a.yMove);
        assert(fabs((b.mean-a.mean)/a.weight)<1.1);
        printf("zone %-14s N%02d dMean %+.2f, x/y %.3f -> %.3f, along %+.1f%% cross %+.1f%% oblique %+.1f%%\n",
            p.name,a.boards,(b.mean-a.mean)/a.weight,a.x/a.y,b.x/b.y,100*(b.yMove/a.yMove-1),
            100*(b.xMove/a.xMove-1),100*(b.side/a.side-1));
        double lo=1000,hi=-1000,cross=0,move=0,drift=0,opposite=0;
        int count=0;
        for(auto &quad:p.quad){
            double mean[2]={},dx[2]={},dy[2]={},ob[2]={};
            int n=0;
            for(int j=0;j<9;++j)for(int i=0;i<13;++i){
                float x=(i+.5f)/13.f,y=(j+.5f)/9.f;
                V2 at=(1-y)*((1-x)*quad[0]+x*quad[1])+y*((1-x)*quad[2]+x*quad[3]);
                for(size_t h=0;h<old.firsts.size();++h){
                    const auto &l=old.vertices[old.firsts[h]].p,&r=old.vertices[old.firsts[h]+4].p;
                    if(at.x<l.x+.015f || at.x>r.x-.015f || at.y<l.y+.015f || at.y>r.y-.015f)continue;
                    for(int s=0;s<2;s++){
                        auto m=Material::from(s?candidate:old,int(h));
                        auto g=[&](double u,double v){return mat.G(m,at.x+u,at.y+v,p.x,p.y);};
                        double v=g(0,0);
                        if(s==0 && &quad==&p.quad[0]){
                            // First trial, the opposite quarter turn and a slightly stronger 01C.
                            mat.amplitude=.85f;
                            opposite+=mat.G(m,at.x,at.y,p.x,p.y,uv(.23f,-.52f))-v;
                            mat.amplitude=.80f;
                        }
                        mean[s]+=v;dx[s]+=fabs(g(.006,0)-v);dy[s]+=fabs(g(0,.006)-v);
                        ob[s]+=fabs(g(.00065,.0016)-v);
                    }
                    ++n;break;
                }
            }
            assert(n>0);
            double shift=(mean[1]-mean[0])/n;
            lo=std::min(lo,shift);hi=std::max(hi,shift);
            if(&quad==&p.quad[0]){
                count=n;drift=shift;move=ob[1]/ob[0];cross=(dx[1]/dy[1])/(dx[0]/dy[0]);
            }
        }
        assert(count>50 && fabs(drift)<5 && move<1);
        printf("local %-14s N%3d dMean %+.2f [%+.2f,%+.2f] orientation %.3f oblique %+.1f%% trial_dMean %+.2f\n",
            p.name,count,drift,lo,hi,cross,100*(move-1),opposite/count);
    }
'''
        if fitted and study:
            fittedCode+=r'''

    for(float amp:{.80f,.85f}) for(V2 pair:{uv(.23f,-.52f),uv(-.23f,.52f),uv(-.24f,.50f),uv(-.25f,.54f)}){
        mat.amplitude=amp;
        double d=0,peak=0,rms=0,bias=0,n=0,maxDrift=0,nn=0,nn2=0,ori=0;
        for(size_t h=0;h<old.firsts.size();h++){
            auto &l=old.vertices[old.firsts[h]].p,&r=old.vertices[old.firsts[h]+4].p;
            if(r.y-l.y<.14||r.x-l.x<.13)continue;
            auto m=Material::from(old,h);
            double board=0;
            for(int q=0;q<7;q++){
                double mi=0;
                for(int j=0;j<4;++j)for(int i=0;i<8;++i){
                    float u=(i+.5f)/8,v=(q+(j+.5f)/4)/7.f;
                    double x=l.x+.006+(r.x-l.x-.012)*u,y=l.y+.006+(r.y-l.y-.012)*v;
                    double g=mat.G(m,x,y,.002,.004,pair)-mat.G(m,x,y,.002,.004);
                    mi+=g/32;
                }
                board+=mi/7;peak=std::max(peak,fabs(mi));d+=fabs(mi);n++;rms+=mi*mi;
            }
            bias+=board;maxDrift=std::max(fabs(board),maxDrift);nn++;
        }
        assert(nn==189);
        double maxX=.0,maxB=.0,maxY=.0,diag=.0;
        for(auto p:areas){
            auto a=scan(old,mat,p.x,p.y,1,1,uv(0,0),p.zone);
            auto b=scan(old,mat,p.x,p.y,1,1,pair,p.zone);
            nn2++;ori+=b.x*a.y/(a.x*b.y);
            maxX=std::max(maxX,b.xMove/a.xMove);maxY=std::max(maxY,b.yMove/a.yMove);
            maxB=std::max(maxB,fabs((b.mean-a.mean)/a.weight));diag=std::max(diag,b.side/a.side);
        }
        printf("QUARTER %.2f %.2f/%.2f: dG meanAbs %.3f rms %.3f peak %.3f bias %+.3f peakBoard %.3f  maxRegion %.3f x %.3f y %.3f diag %.3f orientation %.3f\n",
            amp,pair.x,pair.y,d/n,sqrt(rms/n),peak,bias/nn,maxDrift,maxB,maxX,maxY,diag,ori/nn2);
    }

    mat.amplitude=.80f;
'''
        program=program.replace('/*FITTED*/',fittedCode)
        cmd(flags+['-O1','-x','c++','-','-o','check'],program.encode())
        with Popen([tmp+'/check'],cwd=tmp,env=env,stdin=PIPE) as proc:
            for name in ['00C','01C','01N']:
                data=readimg(base/('Assets/Textures/'+name+'.jpg'))
                assert len(data)==2048*2048*3
                if name.endswith('C'):direction(name,data)
                proc.stdin.write(data)
                del data
            proc.stdin.close()
            assert proc.wait()==0
# Visual contacts in round16/verify. A fit estimates pixel footprints, not actual
# camera telemetry. No pixel values are written back to any original image.
pins={
 'radio':[(415,461),(449,449),(416,478),(709,461),(667,439)],
 'glimpse':[(351,534),(402,520),(347,565),(759,529),(705,493),(686,448)],
 'shelf':[(314,465),(735,489),(377,490),(422,447),(733,525),(794,597),(460,526)],
 'leg':[(205,485),(735,487),(333,515),(324,458),(781,527),(947,597),(501,549)],
 'drop':[(216,451),(785,468),(334,496),(354,409),(829,549),None,(482,572)],
 'toy':[(367,397),(894,511),None,(495,367),(859,640)],
 'speed':[(467,397),(774,402),(759,417),(830,395),(936,411)],
 'door':[(444,476),(847,481),(848,505),(918,467),(1051,486)]
}
# Solid timber samples. Coordinates exclude the right and lower edge.
windows={
 'radio':[(272,580,343,616),(735,523,830,588)],
 'glimpse':[(476,587,507,608),(791,548,879,606)],
 'shelf':[(182,525,297,565),(915,548,963,588)],
 'leg':[(235,542,337,592),(895,518,994,559)],
 'drop':[(76,535,130,590),(903,542,1017,592)],
 'toy':[(366,527,448,573),(542,559,612,601)],
 'speed':[(458,505,488,570),(872,518,935,564)],
 'door':[(467,576,540,614),(345,549,400,588)]
}
def landmarks(key):
    if key in ('radio','glimpse'):
        return [(-.318,-3.328),(-.276,-3.287),(-.275,-3.42),(.148,-3.346),(.102,-3.202),(.145,-2.974)]
    if key in ('door','speed'):return [(-.564,-.465),(.623,-.56),(.512,-.765),(.91,-.467),(1.239,-.616)]
    return [(-.692,-1.61),(.423,-2.32),(-.455,-2.096),(-.361,-1.204),(.221,-2.646),(.145,-2.974),(-.277,-2.517)]
def fit(key,row):
    # Two caps moved in the impact. Ignore these as camera anchors.
    pts=[(p,q) for p,q in zip(landmarks(key),pins[key]) if q]
    ex,ey,ez=(float(row['eye'+k]) for k in 'XYZ')
    def project(x,y,params,z=-.00015):
        yaw,pitch,tan=params
        u=(x-ex)*cos(yaw)-(y-ey)*sin(yaw)
        v=(x-ex)*sin(yaw)+(y-ey)*cos(yaw)
        scale=324/(tan*(v*cos(pitch)+(z-ez)*sin(pitch)))
        return 576+scale*u,324-scale*((z-ez)*cos(pitch)-v*sin(pitch))
    def loss(params):
        if not .37<params[2]<.8:return 1.e8
        return sum((i-a)**2+(j-b)**2 for (x,y),(a,b) in pts for i,j in [project(x,y,params,.00071)])/len(pts)
    params=(atan2(float(row['posX'])-ex,float(row['posY'])-ey),-.08,.56)
    for k in range(12):
        step=.052*(.5**k)
        for j in range(4):
            q=min([tuple(p+d*step for p,d in zip(params,triple)) for triple in product((-1,0,1),repeat=3)],key=loss)
            if params==q:break
            params=q
    yaw,pitch,tan=params
    def floor(x,y):
        u=(x-576)*tan/324
        w=(324-y)*tan/324
        v=cos(pitch)-w*sin(pitch)
        depth=-(ez+.00015)/(w*cos(pitch)+sin(pitch))
        return ex+depth*(u*cos(yaw)+v*sin(yaw)),ey+depth*(-u*sin(yaw)+v*cos(yaw))
    return floor,lambda x,y:project(x,y,params),sqrt(loss(params))
def photos():
    base16=root/'.work/round16/verify'
    records={r['event']:r for r in csv.DictReader(open(base16/'index.csv'))}
    fitted=[]
    for key,boxes in windows.items():
        data=readimg(base16/'stills'/(key+'.png'))
        assert len(data)==1152*648*3
        def L(x,y):
            i=3*(round(x)+1152*round(y))
            return (26*data[i]+62*data[i+1]+12*data[i+2])/100
        floor,project,error=fit(key,records[key])
        print('%s contact RMS %.2f px'%(key,error))
        for x0,y0,x1,y1 in boxes:
            x=(x0+x1)//2;y=(y0+y1)//2
            p,q=floor(x,y);a,b=floor(x+1,y);c,d=floor(x,y+1)
            wx=(abs(a-p)+abs(c-p))*1000;wy=(abs(b-q)+abs(d-q))*1000
            # Hold each ROI at its fitted scale, shift the projection by one
            # contact-fit RMS along either screen axis to assess uncertainty.
            quads=[]
            for ox,oy in [(0,0),(error,0),(-error,0),(0,error),(0,-error)]:
                quads.append([floor(a+ox,b+oy) for a,b in ((x0,y0),(x1,y0),(x0,y1),(x1,y1))])
            fitted.append((key+str(x0),wx/1000,wy/1000,1 if key in ("radio","glimpse") else 2,quads))
            allY=[];dx=[];dy=[];near=[]
            for j in range(y0,y1):
                for i in range(x0,x1):
                    l=L(i,j);allY.append(l)
                    px,py=floor(i,j)
                    across=project(px+.012,py);along=project(px,py+.012)
                    if not all(x0<=round(m)<x1 and y0<=round(n)<y1 for m,n in (across,along)):continue
                    dx.append(abs(l-L(*across)));dy.append(abs(l-L(*along)))
                    near.append(abs(l-L(i+1,j)))
            allY.sort()
            print(' (%d,%d): approximate %.2f x %.2f mm/px; mean Y %.1f 10-90%% %.1f-%.1f |x+1| %.2f dY(12mm) x %.2f y %.2f'%
               (x0,y0,wx,wy,mean(allY),allY[len(allY)//10],allY[len(allY)*9//10],mean(near),mean(dx),mean(dy)))

    assert len(fitted)==16
    return fitted
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--study',action='store_true')
    ap.add_argument('--photos',action='store_true')
    args=ap.parse_args()
    fitted=photos() if args.photos else []
    check(args.study,fitted)
