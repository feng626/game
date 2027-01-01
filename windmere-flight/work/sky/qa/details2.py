from pathlib import Path
def patch(name,changes):
 p=Path(name);s=p.read_text()
 for a,b in changes.items():
  assert a in s,(a,name)
  s=s.replace(a,b)
 p.write_text(s)
patch('forest.js',{'forest(scene)':'forest(scene,air)','const tile=~~':'if(nearby)air.trunk(x,z,h,.25,size*.66)\n   const tile=~~','crags(scene)':'crags(scene,air)','rock.count=count;':"""const p=detail.attributes.position,A=new T.Vector3(),B=new T.Vector3(),D=new T.Vector3(),m=new T.Matrix4()
 for(let i=0;i<count;i++){
   rock.getMatrixAt(i,m)
   for(let j=0;j<p.count;j+=3){
     A.fromBufferAttribute(p,j).applyMatrix4(m);B.fromBufferAttribute(p,j+1).applyMatrix4(m);D.fromBufferAttribute(p,j+2).applyMatrix4(m)
     air.add(A,B,D)
   }
 }
 rock.count=count;"""})
patch('world.js',{'world(scene,box,cyl)':'world(scene,box,cyl,air)','forest(scene)':'forest(scene,air)','crags(scene);viaduct(scene,box,cyl)':'crags(scene,air)\n const begin=scene.children.length\n viaduct(scene,box,cyl)\n for(let i=begin;i<scene.children.length;i++)air.include(scene.children[i])'})
patch('rider.js',{'const root = new THREE.Group(), tip = new THREE.Object3D()':'''const root = new THREE.Group(), tip = new THREE.Object3D()
  const tilt={value:0},shift={value:0},visibility={value:1}''',
'const mesh=new THREE.Mesh(g,mat)':'''mat.onBeforeCompile=s=>{
      s.uniforms.hunch=tilt;s.uniforms.veer=shift;s.uniforms.appear=visibility
      s.vertexShader='uniform float hunch,veer;\\n'+s.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
        float upper=smoothstep(.162,.667,position.y);
        float tuck=upper*hunch;
        transformed.y-=.164*tuck+.021*abs(veer)*upper;
        transformed.z-=tuck*(.123+.195*max(0.,position.y-.61));
        transformed.x+=veer*upper*.057;`)
      s.fragmentShader='uniform float appear;\\n'+s.fragmentShader.replace('#include <opaque_fragment>',`
        if(appear<.99 && fract(dot(gl_FragCoord.xy,vec2(.754877,.56984)))>appear) discard;
        float rim=1.-abs(dot(normalize(vViewPosition),normal));
        outgoingLight+=.107*pow(max(0.,rim),3.)*vec3(1.,.73,.42);
        #include <opaque_fragment>`)
    }
    const mesh=new THREE.Mesh(g,mat)''','mesh.receiveShadow=false':'mesh.receiveShadow=true','function update(t,dt,boost=0,bank=0,speed=0) {':'function update(t,dt,boost=0,bank=0,speed=0,lean=0,vis=1) {\n    tilt.value=lean;shift.value=bank;visibility.value=vis',
'(.29*boost+.12*speed-.18)':'(.128*boost+.108*speed-.18)','+.128*v*boost':'+.158*v*boost',
'iris=0x392d78':'iris=0x2c3c73','plum=0x552b79':'plum=0x403869'})
patch('trail.js',{'.119+.034*power':'.178+.054*power','vec3(1.,.82,.52)':'vec3(.94,.806,1.)','vec3(1.,.985,.91)*hot*1.8':'vec3(1.35,1.22,1.46)*hot*1.8','glow+=vec3(.74,.59,1.)*ether;':'glow+=mix(vec3(.65,.45,1.4),vec3(1.52,.72,.156),step(.0,x))*ether;','(.23+.113*s+.122*b)':'(.24+.146*s+.17*b)','1.45*d-clock*3.':'.57*d-clock*1.7','1.6*d-clock*1.7':'.65*d-clock*1.7','const lifetime=.42+.21*s+.17*b':'const lifetime=.56+.34*s+.17*b','11+38*s+16*b':'15+39*s+23*b'})
