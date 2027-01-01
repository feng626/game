"""Reuse the native camera, sunlight, object, room and aperture tests in WASM.

The shared player stays untouched. Extract only pure C++ sections; fail early
if a future native player moves an integration point.
"""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[2]
out=ROOT/'.work/weblab'
out.mkdir(parents=True,exist_ok=True)
src=(ROOT/'MacPlayer/Renderer.mm').read_text()
def block(a,b,inside=src):
    i=inside.index(a)
    return inside[i:inside.index(b,i+len(a))]
def change(s,a,b):
    assert s.count(a)==1, a
    return s.replace(a,b)
def emit(code):
    chunks.append(code.rstrip()+"\n")
chunks=[]
emit(block('M orthoLight(','static auto halfRGBA'))
emit(block('static int visibleContacts','void Renderer::render'))
emit('void BrowserView::setup(const Scene& s){\n    scene=&s;\n    sections.build(s);details.build(s);walls.build(s);\n'+
     block('    needsCut.resize(', '    textures();')+'}')
emit(block('void Renderer::gather','void Renderer::draw').replace('Renderer::','BrowserView::'))
draw=block('void Renderer::draw','void Renderer::depthPass')
draw=change(draw,'Renderer::draw(Encoder enc,','BrowserView::draw(int enc,')
draw=re.sub(r'^\s*\[enc setVertex(?:Bytes|Buffer):.*$','',draw,flags=re.M)
draw=change(draw,'check(last+int(liveCuts.size())<=maxInstances*6,@"Batch limit");',
            'if(last+int(liveCuts.size())>int(stream.size()))std::abort();')
draw=change(draw,'static_cast<Instance*>(instances[serial%3].contents)','stream.data()')
draw=re.sub(r'\[enc setRenderPipelineState:(.*?)\];',r'pipe=\1;',draw)
draw=change(draw,block('        if(!live.buffer)live.buffer=', '        if(stage==-1){',draw),'')
draw=change(draw,block('        [enc drawIndexedPrimitives:', '        ++used;',draw),
            '        cutCommand(*live.draw,used);\n')
emit(draw.replace("shadow[stage].width","resolution[stage]"))
emit('void BrowserView::streamCuts(const Shot& shot){\n    liveCuts.clear();\n'+
    block('    for(const auto& part:shot.carvings){','// Upload only on first use'))
emit('void BrowserView::subject(const Shot& shot){\n    int e=0; auto dest=stream.data();\n'+
     block('        // A size-relative near plane','        [e setVertexBytes:&depthMap')+
     '        passes[6].map=depthMap;\n'+
     block('        // Keep repeated tyres', '    }\n    [e endEncoding];')+'}')
emit('void BrowserView::caught(const Shot& shot){\n'+
    block('    frame.catchUV={};\n    if(frame.clean','    if(!biteEdge)')+
    block('    M crop=frame.camera;','    [e setVertexBytes:')+
    '''    auto before=commands.size();
    passes[7].map=crop;
    if(cut){
        const auto& p=shot.carvings[found.carving];
        if(p.object&&!p.object->triangles.empty()){
            stream[used]={p.transform,p.tint,{}};
            cutCommand(p,used++);
        }
    }else for(int i=0;i<found.count;i++){
        auto& d=shot.moving[found.first+i];
        auto& mesh=scene->meshes[d.mesh];
        if(mesh.cutout||mesh.film||!mesh.count)continue;
        stream[used]={d.transform,d.tint,d.mark};
        indexed(0,d.mesh,0,mesh.count,1,used++);
    }
    if(commands.size()>before)frame.catchUV={.5f+.5f*aim.x,.5f-.5f*aim.y,scaleX,scaleY};
}''')
emit('bool BrowserView::mirrorVisible(bool active){\n'+
      block('    if(active){\n        // Only Water','    // Keep a permanent transparent sample')+
      '    return active;\n}')
f=block('    frame.clean=clean?1.f:0.f;', '    check(draws.size()-firstDraw')
f=change(f,'        if(!shadow[4])shadow[4]=tex(zFormat,1024,1024);','')
f=change(f,block('    }else if(shadow[4]', '    frame.opening=',f),'    }\n')
f=f.replace('shadow[','resolution[').replace('].width',']')
f=change(f,'    bool streetView=', '    streetView=')
f=change(f,'    const bool skylight=', '    skylight=')
f=change(f,'    int preset=', '    preset=')
emit('void BrowserView::lights(const Shot& shot){\n'+f+'}')
(out/'camera.inc').write_text('\n'.join(chunks))

