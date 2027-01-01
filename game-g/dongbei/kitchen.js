import {random} from '../snow/ice.js'
import {TAU} from '../snow/road.js'

// World units are metres. Floor at .34, lid .92 above it. Pan, kettle,
// steam and all the rings share the same support plane.
export const hob=1.265
export const stoveView={x:16.928,z:.931,yaw:2.018,pitch:-.472}
export function brickRange(k,m,colors){
  const {iron,black,rust,grey}=colors
  const rng=random(552)
  k.box(18.089,.738,1.431,1.46,.832,1.721,m.brick)
  k.box(18.089,1.162,1.431,1.61,.146,1.854,m.darkbrick)
  k.box(18.089,1.224,1.431,1.648,.036,1.894,m.sheet,0,0,0,.015)
  // Soot-black removable rings let the same opening take either vessel.
  for(let j=0;j<5;j++)k.cyl(18,hob-.023+j*.0036,1.43,.566-.087*j,.016,j%2?0x252d2e:0x384141,0,0,0,68)
  k.cyl(18.628,2.326,1.916,.132,2.186,m.sheet,0,0,0,28)
  for(let i=0;i<5;i++)k.cyl(18.628,1.292+i*.46,1.916,.143,.052,i===0?rust:iron,0,0,0,28)
  // Refractory mouth and an open iron door hinged on the right.
  k.box(17.325,.753,1.431,.114,.642,.93,black)
  for(const s of [-1,1]){
    k.box(17.247,.753,1.431+s*.451,.117,.712,.079,m.sheet)
    k.box(17.241,.753+s*.326,1.431,.122,.052,.875,m.sheet)
    k.cyl(17.195,.755+s*.229,1.879,.05,.114,m.metal)
  }
  k.box(17.024,.753,2.029,.047,.61,.448,m.sheet,0,-.875,0,.011)
  for(let j=0;j<5;j++)k.box(16.996,.537+.101*j,2.006,.02,.029,.311,black,0,-.875,0,.008)
  k.box(17.149,.437,1.43,.362,.049,.83,iron)
  for(let j=0;j<23;j++)k.ball(16.973+rng()*.151,.458,1.089+rng()*.687,.022,.009,.016,j%2?0x565659:0x382c27,6)
  // A few kitchen utensils hang on the masonry wall to the left of the flue.
  k.box(19.104,2.291,.924,.084,.104,1.772,m.oak,0,0,0,.009)
  for(let j=0;j<4;j++){
    const z=.465+j*.23
    k.beam([19.104,2.292,z],[18.945,2.321,z],.014,m.metal)
    k.pipe([[18.958,2.184,z-.011],[18.968,2.326,z-.031],[18.963,2.332,z+.021],[18.958,2.184,z+.016]],.009,iron)
    const r=j===0?.344:[.1,.167,.089,.128][j]
    if(j===0){
      // Worn oak chopping board and cleaver.
      k.box(18.956,1.948,z-.114,.063,.584,.345,m.oak,0,0,0,.038)
      k.box(18.893,1.921,z-.105,.028,.233,.128,m.metal,.329,0,0,.01)
      k.box(18.887,2.115,z-.011,.033,.207,.047,m.timber,.329,0,0,.019)
    }else{
      const y=j===1?1.747:1.802+.011*j
      k.beam([18.958,2.224,z],[18.932,y,z],.014,j===3?m.timber:m.metal,9,.009)
      k.cyl(18.955,2.118,z,.026,.221,j===2?0x135348:0x6c3418)
      k.ball(18.932,y,z,r*.416,r,r*.738,j===3?m.timber:m.metal,14)
      k.ball(18.899,y+.007,z,r*.134,r*.853,r*.605,j===3?0x613211:grey,14)
    }
  }
  // Salt jar, two enamel bowls and a pair of chopsticks near the far edge.
  k.cyl(18.591,1.36,.696,.086,.224,0x522311,0,0,0,24,.071)
  k.cyl(18.591,1.469,.696,.087,.03,0x914529,0,0,0,24)
  k.ball(18.591,1.491,.696,.036,.024,.036,0x693117,11)
  k.sign('盐',18.499,1.361,.696,.091,.096,'#1f1511','#f2cf8c',false,-Math.PI/2)
  for(let j=0;j<2;j++){
    const y=1.293+j*.041
    k.cyl(18.274,y,.711,.057,.091,0xf3e7c8,0,0,0,32,.119)
    k.cyl(18.274,y+.048,.711,.121,.008,0x183f71,0,0,0,32)
    k.cyl(18.274,y+.053,.711,.111,.003,0xe2d9c8,0,0,0,32)
  }
  for(let j=0;j<2;j++)k.beam([18.064,1.401,.611+j*.021],[18.467,1.401,.795+j*.02],.008,m.oak,7,.005)
  const z=1.546
  k.beam([19.039,2.31,z],[18.925,2.274,z],.008,iron)
  k.cyl(18.93,2.01,z,.006,.529,0x955220)
  for(let j=0;j<15;j++){
    const a=j*TAU*.388,y=2.255-j*.029,d=.105*rng()+.036
    const point=(s,h)=>[18.93+Math.cos(a)*s*d,y-h,z+Math.sin(a)*s*d]
    k.beam(point(0,0),point(.45,.023),.006,0xb68536,6)
    k.beam(point(.45,.023),point(.89,.083),.031,j%2?0xa0180b:0xbc2812,9,.026)
    k.beam(point(.89,.082),point(1.12,.154),.026,0x891407,9,.003)
  }
}
