from pathlib import Path
p=Path('castle.js')
s=Path('../castle.js').read_text().replace("import * as THREE from 'three';","""import * as THREE from 'three';
import {stonework,patina} from './masonry.js'
import {maps,lightState,weather} from './materials.js'
import {buildHall} from './hall.js'
""")
s=s.replace('p:[],col:[],uv:[],idx:[]','p:[],col:[],uv:[],idx:[],panels:[]')
s=s[:s.index('  function masonry')]+"""
  const stone=surface(),tile=surface(),slit=surface(),facade=surface()
  stone.mat=stonework('wall');slit.mat=stonework('slit');facade.mat=stonework('facade')
  tile.mat=patina()
  const trim=surface(null),metal=surface(null,{roughness:.31,metalness:.32,emissive:0x2f1d05});
  weather(trim.mat,.56);const floor=surface(null,{map:maps.pebble})
  const light=surface(null,{emissive:0xffaf37,emissiveIntensity:1.96});
"""+s[s.index('  const shade='):]
s=s.replace('const ivory=0xe9d7b6,beige=0xc7af89','const ivory=0xd7cbac,beige=0xad9d82')
s=s.replace('m.uv.push(U,V,U+u,V,U+u,V+v,U,V+v);',"""if(m===stone||m===slit||m===facade){
      const id=Math.abs(Math.sin(.225*a[0]+.081*a[2]+a[1]*.071)*57.158)%1
      m.panels.push(U,V,id,U+u,V,id,U+u,V+v,id,U,V+v,id)
      const len=Math.hypot(a[0]-b[0],a[2]-b[2],a[1]-b[1])/5.6
      const height=Math.hypot(a[0]-d[0],a[1]-d[1],a[2]-d[2])/5.6
      const startA=U||a[0]*.093+a[2]*.081
      const startB=a[1]/5.6
      const vc=Math.abs(d[1]-a[1])<.1?startB+height:d[1]/5.6
      m.uv.push(startA,startB,startA+len,startB,startA+len,vc,startA,vc)
    }else m.uv.push(U,V,U+u,V,U+u,V+v,U,V+v);""")
s=s.replace("g.setIndex(b.idx);g.computeVertexNormals();","""if(b.panels.length)g.setAttribute('panels',new THREE.Float32BufferAttribute(b.panels,3));
    g.setIndex(b.idx);g.computeVertexNormals();""")
s=s.replace('m.uv.push(startA,startB,startA+len,startB,startA+len,vc,startA,vc)','m.uv.push(startA,startB,startA+len,startB,startA+len,vc,startA,vc)')
s=s.replace('const cap=rand()>.52?0xebf6ff:0xbacde1;',"""const cap=rand()>.74?0x3f94a2:rand()>.39?0x335a73:0x223947;""")
s=s.replace('quad(tile,white','quad(tile,0x446577')
s=s.replace('const band=(y,h,R,col,m=trim)=>','const band=(y,h,R,col,m=trim)=>')
s=s.replace('band(eave,.43,r+1.1,dark);','''band(eave,.43,r+1.1,dark);
    for(let i=0;i<n;i++){
      const a=(i-.5)*tau/n
      const x1=x+(r+.2)*Math.sin(a),z1=z+(r+.2)*Math.cos(a);
      box(x1,z1,.56,.56,eave-2.38,1.59,beige)
    }''')
s=s.replace('const H=s===1?77:90;', 'const H=s===1?93:83;')
s=s.replace('tower(s*45,-36,12,H,38,true)','tower(s*45,-36,12,H,42,true)')
s=s.replace('box(0,0,22.5,173,15.9,.21,0xb3a490,stone);','box(0,0,25,243,15.9,.21,0xffdcc2,floor);')
s=s.replace(',.27,173,16.06,.09,gold',',.27,242,16.11,.09,beige').replace(',.67,173,16.07,.15,ivory',',.91,242,16.12,.15,ivory')
s=s.replace('35,7.5,15.9,.18,0xbaaf99,stone','35,7.5,15.91,.188,0xffdac1,floor')
s=s.replace('for(const Z of [26,45,61,79])','for(const Z of [48,61,79,93,112])')
s=s.replace('const z=s*22.36;','const z=s*22.36;')
s=s.replace('return (t=0)=>{','return (t=0)=>{\\n    animateHall(t);'.replace('\\n','\n'))
s=s[:s.index('  // Arched fly-through.')]+"""  const helpers={quad,box,ring,foot,pennant,tower,roof,wing,stone,facade,slit,tile,light,trim,metal,clock,cloth,floor,beige,ivory,white,gold,dark,addCylinder,addBox,surface,rand}
  const animateHall=buildHall(scene,helpers)
"""+s[s.index('  tower(0,0,4.75,91'):]
s=s.replace('tower(0,0,4.75,91,18,true,76)','tower(0,0,5.7,99,28,true,77)')
s=s.replace('tower(s*23,21,6.83,70,24,true);','tower(s*20,38,5.1,70,18,true);').replace('tower(s*23,-21,7.75,79,28);','tower(s*20,-38,5.8,75,23);')
s=s.replace('  let clothPosition;',"""  let clothPosition;""")
p.write_text(s)

