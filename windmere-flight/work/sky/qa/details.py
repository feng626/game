from pathlib import Path
def patch(p,changes):
 s=Path(p).read_text()
 for a,b in changes.items():
  if a not in s: print(p,a,'missing')
  s=s.replace(a,b)
 Path(p).write_text(s)
patch('castle.js',{
 "import {buildHall} from './hall.js'":"import {buildHall} from './hall.js'\nimport {districts} from './district.js'",
 '  let clothPosition;':'  const animateCourt=districts(scene,helpers)\n  let clothPosition;',
 '    animateHall(t);':'    animateHall(t);animateCourt(t);',
 '0x73a753':'0x4e7436',
 'ring(x,z,1.64,.02,17.6,4.7,10,trim,0x2e6650);':'''for(let u=0;u<5;u++)ring(x,z,1.35-.15*u,1.57-.23*u,17.49+.74*u,.92,10,trim,0x35542b,true);
          ring(x,z,.74,.02,21.67,1.24,10,trim,0x3b693a);''',
 'ring(X,Z,1.12,.08,Y,5.7,8,tile,white);':'ring(X,Z,1.12,.08,Y,5.7,8,tile,0x426070);',
 'const count=Math.round(d/7.2);':'const count=Math.round(d/7.2);',
 'if(j===0||j===count)continue;':'if(j===0||j===count)continue;',
 'const u=x+s*(w*.5-.83),v=x+s*(w*.5-5.9),Y=H+1.25;':'const u=x+s*(w*.5-.35),v=x+s*(w*.5-5.9),Y=H+1.25;',
 '0xefffee':'0xefffee'
})
patch('masonry.js',{'lightness=clamp(.402+(r-.065)*3.39+(c-.282)*.664':'lightness=clamp(.473+(r-.065)*3.28+(c-.282)*.578','1.19,1.046,.79':'1.15,1.066,.859','smoothstep(.925-(.58*night+.35*dusk),.969-(.58*night+.35*dusk)':'smoothstep(.91-(.613*night+.35*dusk),.962-(.613*night+.35*dusk)','step(pane.r*1.29+.003,pane.b)':'smoothstep(.0,.023,pane.b-pane.r*.995)','vec3(1.39,.657,.151)':'vec3(1.55,.742,.158)'})
patch('hall.js',{'plane(s*13.59,22,43.2':'plane(s*13.59,24.42,35.28','plane(s*22.405,25,54':'plane(s*22.405,25,53.45','[-s*6.85,52.24,z],[s*6.85,52.24,z],[s*6.85,65.94,z],[-s*6.85,65.94,z]':'[-s*5.48,55.73,z],[s*5.48,55.73,z],[s*5.48,66.69,z],[-s*5.48,66.69,z]','59.06+r*sin(t)':'61.21+r*sin(t)','6.77,a':'5.41,a','7.51,a':'5.82,a','7.51,b':'5.82,b','6.77,b':'5.41,b','7.52,a':'5.82,a','7.68,a':'5.99,a','7.68,b':'5.99,b','7.52,b':'5.82,b','box(s*12.91,0,1.5,76,16.2,6.1,wood)':'box(s*12.91,0,1.5,76,16.2,6.1,wood,true)'})
patch('atmosphere.js',{'max(0.,vFogDepth-48.)':'max(0.,vFogDepth-90.)','fDepth*(.24+fLow*.24+fGround*.38+fDepth*(.67+fLow*.55))':'fDepth*(.126+fLow*.13+fGround*.215+fDepth*(.87+fLow*.54))','[-330,375,166]':'[-330,394,209]','power:3.52':'power:3.83','fill:1.04':'fill:1.09'})
patch('terrain.js',{'const shore=max(h0,h1,h2,isthmus,fringe,islands)':'const shore=max(h0,h1,h2,isthmus,fringe,islands)\n if(z>121&&abs(x)<20)return min(shore,16-smooth(121,146,z)*22*smooth(20,9,abs(x)))','h=crest.y+min(50.,length(crest.xz)*.012)+q*114.+r*237.+abs(nor.y)*96.':'h=crest.y*.73+min(48.,length(crest.xz)*.012)+q*162.+r*331.+abs(nor.y)*104.','const crest=211*lift+155*layer+74*sin(9*a+layer*28)+108*cos(a*5+layer)+90':'const crest=176*lift+119*layer+75*sin(9*a+layer*28)+94*cos(a*5+layer)+78','abs(f)*137+g*42-abs(k)*28':'abs(f)*141+g*67-abs(k)*57+23*n(x,z,7)','-100*smooth(-.85,.52,sz)':'-126*smooth(-.8,.54,sz)'})
patch('forest.js',{'j<42;j++':'j<32;j++','u=j/42,b=827-808*u,size=(1-u)**.64*218+12':'u=j/32,b=804-783*u,size=(1-u)**.83*210+8','m<10;m++':'m<9;m++','h=b+rand()*28,down=size*(.36+.18*rand())':'h=b+rand()*17,down=size*(.51+.16*rand())','(.44+rand()*.64)':'(.35+rand()*.69)','(.86+rand()*.52)':'(1.01+rand()*.63)','(.78*v,1.03*v,.94*v)':'(.78*v,1.03*v,.94*v)',' .53+pineHeight*.78':' .75+pineHeight*.87','=.53+pineHeight*.78':'=.75+pineHeight*.87','(.46,':'(.46,','wide:.72+.41*rand()':'wide:.81+.56*rand()'})
