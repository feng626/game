"""Build the WebGPU port of the actual town material from the Metal sources.
Run from any directory. Slang is used only on the build machine.
"""
import os,re,subprocess,sys,json
from pathlib import Path
root=Path(__file__).resolve().parents[2]
build=root/'.work/weblab'
dist=root/'Web/dist/shaders'
build.mkdir(exist_ok=True,parents=True)
dist.mkdir(exist_ok=True,parents=True)
slang=os.environ.get("SLANGC",str(build/'slang/bin/slangc'))
src=(root/'Assets/Street.metal').read_text()
header=(root/'Assets/GPU.hpp').read_text()
def block(start,end,s=src):
    k=s.index(start)
    return s[k:s.index(end,k+len(start))]
def body(name):
    p=src.index('{',src.index(name+'('))
    i=p+1;level=1
    while i<len(src) and level:
        if src[i:i+2]=='//':i=src.index('\n',i);continue
        level+=(src[i]=='{')-(src[i]=='}');i+=1
    return src[p:i]

preamble=header[header.index('struct Frame'):]+r"""
struct Vertex {float3 p;float3 n;float2 uv;uint color;uint params;};
struct ModelIn {
    float3 p : TEXCOORD9;
    float3 n : TEXCOORD10;
    float2 uv : TEXCOORD0;
    uint color : TEXCOORD1;
    uint params : TEXCOORD2;
    float4 c0:TEXCOORD3;
    float4 c1:TEXCOORD4;
    float4 c2:TEXCOORD5;
    float4 c3:TEXCOORD6;
    float4 tint:TEXCOORD7;
    float4 mark:TEXCOORD8;
};
struct Out {
    float4 p : SV_Position;
    float3 wp : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 color : TEXCOORD3;
    float4 local : TEXCOORD4;
    nointerpolation uint params : TEXCOORD5;
    nointerpolation float cut : TEXCOORD6;
    nointerpolation float4 mark : TEXCOORD7;
};
struct Pixel {float4 hdr:SV_Target0;float4 aux:SV_Target1;};
struct CutPixel {float4 hdr:SV_Target0;float4 aux:SV_Target1;uint visible:SV_Coverage;};
struct Screen {float4 p:SV_Position;float2 uv:TEXCOORD0;};
struct Control {float4x4 map;float4 props;};
[[vk::binding(0,0)]] ConstantBuffer<Frame> f;
[[vk::binding(1,0)]] ConstantBuffer<Control> ctl;
[[vk::binding(2,0)]] SamplerState tri;
[[vk::binding(3,0)]] SamplerState lin;
[[vk::binding(4,0)]] SamplerState pointS;
[[vk::binding(5,0)]] SamplerComparisonState shadowS;
[[vk::binding(6,0)]] SamplerState prints;
uint2 texSize(Texture2D<float4> t){uint w,h;t.GetDimensions(w,h);return uint2(w,h);}
uint2 depthSize(DepthTexture2D t){uint w,h;t.GetDimensions(w,h);return uint2(w,h);}
"""
model_setup="""
    Vertex v={input.p,input.n,input.uv,input.color,input.params};
    Instance m={float4x4(input.c0,input.c1,input.c2,input.c3),input.tint,input.mark};
"""
common=block('inline bool sodaGlass','vertex float4 shadowVertex')
mv=body('modelVertex')
mv=mv[mv.index('    Out o;'):].replace('vertices[id],models[j]','v,m')
vert=common+'Out modelVertex(ModelIn input){\n'+model_setup+mv+"""
float4 shadowVertex(ModelIn input):SV_Position{
"""+model_setup+"""
    return mul(float4(vertexPosition(v,m,f),1),ctl.map);
}
Screen fullscreen(uint id:SV_VertexID)"""+body('fullscreen')
data=block('float3 ray(', 'fragment Pixel sky(')+block('float noise(', 'struct CutPixel')+block('uint coverageMask(', 'fragment CutPixel leafCluster')+block('inline bool distantPane(', 'fragment half4 reflected')+block('float riverNoise(', 'kernel void printFrames')+block('float2 movieUV(', 'fragment CutPixel shadeTownV5')+block('float airborneDust(', 'fragment half4 atmospheric')+src[src.index('}',src.index('return ',src.index('fragment half4 atmospheric')))+1:src.index('fragment half4 spreadLight')]+src[src.index('// A ring of light'):src.index('fragment half4 finalize')]
# Atmospheric has several early exits.
atm=src.index('fragment half4 atmospheric')
end=src.index('{',atm)+len(body('atmospheric'))
data=data[:data.index('float airborneDust(')]+block('float airborneDust(', 'fragment half4 atmospheric')+src[end:src.index('fragment half4 spreadLight')]+src[src.index('// A ring of light'):src.index('fragment half4 finalize')]

def args(s):
    depth=0;last=0
    for i,c in enumerate(s):
        if c==',' and depth==0:
            yield s[last:i].strip()
            last=i+1
        depth+=(c=='(')-(c==')')
    yield s[last:].strip()
def samples(s):
    pat=re.compile(r'\b(\w+)\.sample\(')
    while m:=pat.search(s):
        level=1;i=m.end()
        while level:
            c=s[i];level+=(c=='(')-(c==')');i+=1
        name=m[1]
        term=list(args(s[m.end():i-1]))
        sampler,coord,*rest=term
        if name in ('hi','hn','low','ln'):
            coord='float3('+coord+',float('+rest.pop(0)+'))'
        if rest:
            assert len(rest)==1 and rest[0].startswith("gradient2d("),rest
            result=f"{name}.SampleGrad({sampler},{coord},{rest[0][11:-1]})"
        elif sampler=='pointS' and name in ('tex','subject','playerDepth','targetEdge'):
            result=f"{name}.SampleLevel({sampler},{coord},0.f)"
        elif sampler in ('lin','pointS'):
            result=f"{name}.SampleLevel({sampler},{coord},0.f)"
        else:result=f"{name}.Sample({sampler},{coord})"
        s=s[:m.start()]+result+s[i:]
    return s
def convert(s):
    s=re.sub(r'//[^\n]*','',s)
    s=s.replace('fast::','').replace('constexpr ','const ')
    s=s.replace('device const Vertex &v','Vertex v').replace('constant Instance& i','Instance i')
    # Each shader uses one frame. Eliminate helper parameters so no pass
    # copies the large frame arrays into per-fragment stack variables.
    s=re.sub(r',\s*constant Frame\s*&\s*f\b','',s)
    s=re.sub(r',\s*f\s*(?=[,)])','',s)
    s=s.replace("sodaRoomVisible(constant Frame& f)","sodaRoomVisible()").replace("sodaRoomVisible(f)","sodaRoomVisible()")
    s=re.sub(r'\bin\b','frag',s)
    s=re.sub(r'\bsample\b(?!\()','samp',s)
    s=re.sub(r'\bhalf([234]?)\b',r'float\1',s)
    s=re.sub(r'(?<=[.\d])h\b','f',s)
    s=s.replace('thread float3&','inout float3 ').replace('thread float&','inout float ')
    s=s.replace('texture2d_array<float>','Texture2DArray<float4>').replace('texture2d<float>','Texture2D<float4>').replace('depth2d<float>','DepthTexture2D')
    s=s.replace('i.matrix*float4(float3(v.p),1)','mul(float4(v.p,1.f),i.matrix)').replace('f.camera*float4(o.wp,1)','mul(float4(o.wp,1.f),f.camera)').replace('mat*float4(p,1)','mul(float4(p,1.f),mat)')
    s=s.replace('discard_fragment()','discard')
    s=s.replace('select(float3(2.7425f,-5.44f,0.f),float3(5.78f,-.268f,3.1f),r>0.f)','lerp(float3(2.7425f,-5.44f,0.f),float3(5.78f,-.268f,3.1f),float3(r>0.f))')
    for a,b in {'mix':'lerp','fract':'frac','dfdx':'ddx','dfdy':'ddy','noise':'townNoise'}.items():
        s=re.sub(r'\b'+a+r'\(',b+'(',s)
    s=s.replace('.sample_compare(','.SampleCmpLevelZero(')
    s=re.sub(r'\b(\w+)\.get_(width|height)\(\)',lambda m:('depthSize' if m[1]=='tex' else 'texSize')+'('+m[1]+').'+('x' if m[2]=='width' else 'y'),s)
    return samples(s)

stages=['modelVertex','shadowVertex','fullscreen','sky','leafCluster','reflected','shadeTownV5','shadePlain','atmospheric','spreadLight','finalize','paper']
def source(name):
    if name in stages[:3]:return preamble+convert(vert)
    if name=='paper':
        return preamble+convert(common+data)+"""
float4 paper(Screen frag):SV_Target0{
    float2 uv=frag.uv;
    if(ctl.props.x<0)return float4(koiPrint(float2(-1.533f,2.125f)+(uv-.5f)*float2(.962f,1.148f),.0026f),1.f);
    return float4(inkFilm(float2(-2.287f,1.579f)+uv*float2(3.511f,1.248f),ctl.props.x,int(ctl.props.y)),1.f);
}"""
    head=re.search(r'fragment (\w+) '+name+r'\((.*?)\)\s*\{',src,re.S)
    args=head[2];ioType=args.split()[0]
    desc=''
    for typ,var,slot in re.findall(r'(\w+<\w+>)\s+(\w+)\[\[texture\((\d+)\)\]\]',args):
        desc+=f'[[vk::binding({slot},1)]] {typ} {var};\n'
    frag=f'{head[1]} {name}({ioType} in)'
    if head[1]=='half4':frag+=':SV_Target0'
    return preamble+convert(common+data)+convert(desc+frag+body(name))
def compile(name):
    stage='vertex' if name in stages[:3] else 'fragment'
    code=source(name)
    p=build/(name+'.slang');p.write_text(code)
    out=build/(name+'.wgsl')
    log=build/(name+'.err')
    proc=subprocess.run([slang,str(p),'-entry',name,'-stage',stage,'-target','wgsl','-matrix-layout-row-major','-o',str(out)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    log.write_bytes(proc.stdout)
    if proc.returncode:
        print(name,"failed",proc.returncode)
        print('\n'.join(x[:155] for x in proc.stdout.decode(errors='replace').splitlines()[:24]))
        sys.exit(1)
    text=out.read_text().replace('@location(0) aux_', '@location(1) aux_')
    # Slang also emits IO annotations on the internal helper struct.
    text=re.sub(r'@interpolate\(flat\)\s+(?!\s*@location)(?=\w+\s*:)', '',text)
    text=re.sub(r'@interpolate\(flat\)\s+(?=@builtin)', '',text)
    # Depth samplers in WGSL use an integer explicit mip level.
    text=re.sub(r'(textureSampleLevel\(\((?:tex|playerDepth|subject|targetEdge)_\d+\).*?, )\(0\.0f\)\)',r'\g<1>(0i))',text)
    # WebGPU permits derivatives in uniform or intentionally divergent
    # branches. The latter are used for per-material texture lookups.
    if stage=='fragment':
        text='diagnostic(off, derivative_uniformity);\n'+text
    (dist/(name+'.wgsl')).write_text(text)
    print(name,len(text),flush=True)
if __name__=='__main__':
    for name in (sys.argv[1:] or stages):compile(name)

