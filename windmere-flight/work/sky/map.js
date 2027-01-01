import {ground} from './world.js'

const tau=2*Math.PI, ink='#091f30', gold='#edc578', ivory='#fff4c6'
const radius=157, zoom=.80
function layer(size){
  const canvas=document.createElement('canvas')
  canvas.width=canvas.height=size
  return canvas.getContext('2d')
}
function disc(c,x,y,r,fill,stroke,w=2){
  c.beginPath(); c.arc(x,y,r,0,tau)
  if(fill){c.fillStyle=fill;c.fill()}
  if(stroke){c.strokeStyle=stroke;c.lineWidth=w;c.stroke()}
}
function shape(c,vertices,color,stroke,w=2){
  c.beginPath()
  for(let i=0;i<vertices.length;i+=2)c.lineTo(vertices[i],vertices[i+1])
  c.closePath(); c.fillStyle=color;c.fill()
  if(stroke){c.strokeStyle=stroke;c.lineWidth=w;c.stroke()}
}
// Sample geography once. Relief and shoreline color follow the real height field.
function atlas(){
  const n=640, terrain=layer(n), size=n*3, c=layer(size)
  const heights=new Float32Array(n*n)
  const image=terrain.createImageData(n,n)
  for(let z=0;z<n;z++)for(let x=0;x<n;x++)
    heights[z*n+x]=ground((x+.5-n/2)*3.6,(z+.5-n/2)*3.6)
  for(let i=0;i<n*n;i++){
    const h=heights[i], left=heights[i-1]??h, top=heights[i-n]??h
    const slope=Math.max(-14,Math.min(14,(h*2-left-top)*1.6))
    const d=slope+3.5*Math.sin(i*.73)*Math.cos(i*.13)+3*Math.sin(i*.018)
    const coast=h>=0&&(h<3||left<0||top<0||heights[i+1]<0||heights[i+n]<0)
    const base=coast?0xb4b68a:h<0?h>-5?0x24606a:0x102e3a:h<24?0x436758:h<50?0x375b50:0x587169
    image.data[4*i]=(base>>16)+d
    image.data[4*i+1]=((base>>8)&255)+d
    image.data[4*i+2]=(base&255)+d
    image.data[4*i+3]=255
  }
  terrain.putImageData(image,0,0)
  c.drawImage(terrain.canvas,0,0,size,size)
  c.translate(size/2,size/2);c.scale(5/6,5/6)
  c.lineJoin='round'
  c.strokeStyle='#ffffdf14'; c.lineWidth=1
  for(let i=-1100;i<=1100;i+=100){
    c.beginPath();c.moveTo(i,-1120);c.lineTo(i,1120);c.moveTo(-1120,i);c.lineTo(1120,i);c.stroke()
  }
  const wall='#c7aa73', roof='#6f6554', terrace='#dfc590'
  function block(x,z,w,h,fill,edge,width=3){
    c.fillStyle=fill;c.fillRect(x-w/2,z-h/2,w,h)
    if(edge){c.strokeStyle=edge;c.lineWidth=width;c.strokeRect(x-w/2,z-h/2,w,h)}
  }
  block(233,36,256,11,roof,terrace)
  for(let i=0;i<=8;i++)block(105+i*32,36,7,18,terrace)
  for(const [x,z,r] of [[390,40,14],[375,15,7],[407,35,7],[90,-252,10],[-117,170,9],[-501,318,7],[653,-370,8]])disc(c,x,z,r,roof,terrace,3)
  block(0,0,207,169,'#526d52')
  block(0,0,22,188,'#cdb585')
  for(const s of [-1,1]){
    for(const k of [-1,1]){
      block(s*66,k*76,58,7,wall)
      block(s*29,k*53,36,7,'#ad9d72')
      for(const x of [37,95])disc(c,s*x,k*76,7,roof,terrace,3)
    }
    block(s*96,0,5,151,wall)
    for(const [x,z,w,d] of [[85,1,17,82],[64,-49,27,49],[55,29,22,58],[37,0,28,28],[20,0,14,44]]){
      block(s*x,z,w,d,roof,terrace)
    }
    for(const [x,z,r] of [[45,-36,13],[80,-44,8],[69,21,8],[23,-21,8],[23,21,8]]){
      disc(c,s*x,z,r,roof,terrace,3)
    }
  }
  block(0,0,26,80,roof,terrace)
  block(0,-100,94,12,roof,terrace)
  block(0,124,21,37,wall,terrace)
  for(const k of [-1,1]){
    block(k*75,93,41,21,roof,terrace)
    block(k*45,-75,34,27,roof,terrace)
    disc(c,k*22,-99,8,roof,terrace,3)
  }
  c.translate(-315,-85)
  function oval(x,z,w,color){
    c.beginPath(); c.ellipse(0,0,x,z,0,0,tau)
    c.strokeStyle=color;c.lineWidth=w;c.stroke()
  }
  oval(68,101,20,'#8d694e');oval(77,110,3,wall);oval(54,86,3,terrace)
  block(0,0,108,3,terrace);disc(c,0,0,16,null,terrace,3)
  for(const s of [-1,1]){
    block(0,s*103,42,23,'#446959')
    for(let i=0;i<=6;i++){
      const a=.37+(Math.PI-.74)*i/6
      block(73*Math.sin(a)*s,106*Math.cos(a),13,13,roof,terrace)
    }
  }
  return c.canvas
}
function bezel(){
  const c=layer(360)
  c.translate(180,180)
  const metal=c.createLinearGradient(-75,-175,95,175)
  for(const [i,color] of [[0,ivory],[.3,gold],[.64,'#ac7840'],[1,'#ffe5a5']])metal.addColorStop(i,color)
  const shade=c.createRadialGradient(0,0,83,0,0,159)
  shade.addColorStop(0,'#00142800');shade.addColorStop(1,'#00112699')
  disc(c,0,0,159,shade)
  disc(c,0,0,166,null,ink,21)
  disc(c,0,0,173,null,metal,4)
  disc(c,0,0,radius,null,metal,2)
  for(let i=0;i<72;i++){
    c.save();c.rotate(i*tau/72)
    c.fillStyle=i%3===0?gold:'#b4935a'
    c.fillRect(-1,-169,2,i%3===0?9:4)
    if(i%18===0&&i!==0)shape(c,[-7,-158,0,-140,7,-158],ivory,ink,1)
    c.restore()
  }
  disc(c,0,-155,20,ink,gold,2)
  c.font='bold 26px Georgia,serif';c.textAlign='center';c.fillStyle=ivory;c.fillText('N',0,-146)
  return c.canvas
}

export function makeMap(canvas,rings){
  const chart=atlas(),frame=bezel(),c=canvas.getContext('2d')
  return function draw(pos,yaw,index){
    c.clearRect(0,0,360,360)
    c.save();c.translate(180,180)
    c.lineJoin='round'
    c.save();disc(c,0,0,radius,ink);c.clip()
    c.save()
    c.scale(1.2*zoom,1.2*zoom)
    c.drawImage(chart,-chart.width/2-pos.x*(5/6),-chart.height/2-pos.z*(5/6))
    c.restore()
    const active=index>=0&&index<rings.length
    const x=i=>(rings[i].x-pos.x)*zoom,y=i=>(rings[i].z-pos.z)*zoom
    if(active){
      c.beginPath();c.moveTo(0,0)
      for(let i=index;i<rings.length;i++)c.lineTo(x(i),y(i))
      c.setLineDash([1,11]);c.lineCap='round'
      c.strokeStyle='#062231a0';c.lineWidth=7;c.stroke()
      c.strokeStyle='#b0f9ec';c.lineWidth=4;c.stroke();c.setLineDash([])
      for(let i=index+1;i<rings.length;i++){
        if(Math.hypot(x(i),y(i))<155)disc(c,x(i),y(i),6,ink,'#a9efe2',3)
      }
    }
    c.restore()
    c.drawImage(frame,-180,-180)
    if(active){
      const a=x(index), b=y(index), r=Math.hypot(a,b)
      if(r>128){
        c.save(); c.rotate(Math.atan2(a,-b))
        shape(c,[0,-151,12,-130,0,-134,-12,-130],gold,ink,3)
        c.restore()
      }else{
        disc(c,a,b,12,'#624829',ink,5);disc(c,a,b,11,null,'#ffde7b',5)
        disc(c,a,b,3,ivory)
      }
    }
    c.rotate(yaw)
    shape(c,[0,-24,15,16,0,9,-15,16],ivory,ink,5)
    shape(c,[0,-19,0,7,12,13],gold)
    c.restore()
  }
}
