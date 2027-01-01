"""Generate the compatibility WebGL2 materials from the same game shaders."""
import shaders,subprocess,json,re,gzip
from pathlib import Path
target=shaders.build/'gl'
target.mkdir(exist_ok=True)
def compile(name):
    vs=name in shaders.stages[:3]
    frag='vertex' if vs else 'fragment'
    path=target/(name+'.glsl')
    slang=target/(name+'.slang')
    slang.write_text(shaders.source(name))
    result=subprocess.run([shaders.slang,str(slang),'-entry',name,'-stage',frag,'-target','glsl','-profile','glsl_450','-matrix-layout-row-major','-o',str(path)],capture_output=True)
    if result.returncode:raise ValueError(name,result.stderr.decode()[:840])
    gl=path.read_text()
    gl=re.sub(r'^#.*$|^layout\(column_major\) \w+;',r'',gl,flags=re.M)
    gl=re.sub(r'layout\(binding[^)]*\)\s*','',gl)
    gl=re.sub(r'\buniform (?:texture2D(?:Array)?|sampler(?:Shadow)?) \w+\s*;','',gl)
    # Match fragment input and vertex output by name. GLSL ES does not
    # accept explicit locations on varyings.
    gl=re.sub(r'layout\(location = (\d+)\)\s*(out|in)\s+(\w+) (\w+);',lambda m:
       (m[2]+' '+m[3]+' '+m[4]+';') if (m[2]=='out')==vs else m[0],gl)
    gl=re.sub(r'entryPointParam_'+name+r'_(\w+)_\d+;',r'entryPointParam_'+name+r'_\1_0;',gl) if vs else gl
    gl=re.sub(r'entryPointParam_'+name+r'_(\w+)_\d+\b',r'frag_\1_0',gl) if vs else gl
    gl=gl.replace('gl_VertexIndex','gl_VertexID').replace('gl_InstanceIndex','gl_InstanceID')
    # Two modes may be used for a single depth texture (comparison and
    # unfiltered reads). They need independent texture units and sampler state.
    bindings={}
    def combined(m):
        kind,key,sampler=m[1],m[2],m[3]
        label='img_'+key+'_'+sampler
        bindings[label]=[kind,key,sampler]
        return label
    gl=re.sub(r'\b(sampler2D(?:Shadow|Array)?)\((\w+)_\d+,\s*(\w+)_\d+\)',combined,gl)
    def size(m):
        a=next(i for i,v in bindings.items() if v[1]==m[1])
        return 'uint(textureSize('+a+',0).'+m[2]+')'
    gl=re.sub(r'textureSize\(\((\w+)_\d+\), 0\)\.(x|y)',size,gl)
    # On GLSL, raw depth returns vec4, while the Metal depth accessor is scalar.
    for i in reversed(list(re.finditer(r'textureLod\(img_(?:playerDepth|closeMap|movers|streetMap|cityMap|subject|targetEdge|skyMap|studioDepth)_pointS,',gl))):
        depth=1;k=i.end()
        while depth:
            depth+=(gl[k]=='(')-(gl[k]==')');k+=1
        gl=gl[:k]+'.r'+gl[k:]
    gl=re.sub(r'gl_SampleMask\[0\]\s*=\s*int\(([^;]+)\);',r'if((\1 & 1u)==0u) discard;',gl)
    # Store every offscreen surface in top-left orientation. Only the final
    # fullscreen triangle keeps the window coordinate convention.
    if vs:
        extra='\n gl_Position.z=2.0*gl_Position.z-gl_Position.w;\n'
        extra+='\n #ifndef PRESENT\n gl_Position.y=-gl_Position.y;\n #endif\n'
        gl=gl.replace('gl_VertexID - gl_BaseVertex','gl_VertexID')
        gl=gl[:gl.rfind('return;')]+extra+'}\n'
    head='#version 300 es\nprecision highp float;\nprecision highp int;\n'
    for key,val in bindings.items():head+='uniform highp '+val[0]+' '+key+';\n'
    gl=head+re.sub('\n\\s*\n','\n',gl)
    (target/(name+'.es')).write_text(gl)
    print(name,len(gl),len(bindings))
    assert len(bindings)<=16
    return [gl,bindings]
if __name__=='__main__':
    result={name:compile(name) for name in shaders.stages}
    (shaders.dist.parent/'gl.bin').write_bytes(gzip.compress(json.dumps(result,separators=(',',':')).encode(),compresslevel=8,mtime=0))

