import oldPhoto from '../assets/year/1988.jpg'

// Reuse the original kitchen print. Its piece of paper, the collision
// surface and the splintering oak underneath still belong to the same
// structure. Only a confirmed photograph can change this material.
export function hangPrint(frame,source){
  if(!frame||!source||source===frame.source)return
  frame.source=source
  const old=new Image(),now=new Image()
  let loaded=0
  const ready=()=>{
    if(++loaded!==2||frame.source!==source)return
    const map=frame.material.map,canvas=map.image,c=canvas.getContext('2d')
    c.save()
    c.setTransform(canvas.width/896,0,0,canvas.height/788,0,0)
    const bg=c.createRadialGradient(450,366,18,450,366,551)
    bg.addColorStop(0,'#fae8bf');bg.addColorStop(1,'#d6ad70')
    c.fillStyle=bg;c.fillRect(0,0,896,788)
    c.strokeStyle='#852712'
    for(const [edge,width] of [[26,9],[42,3]]){
      c.lineWidth=width;c.strokeRect(edge,edge,896-edge*2,788-edge*2)
    }
    const place=(img,x,y,w,angle)=>{
      const h=w*2/3
      c.save();c.translate(x,y);c.rotate(angle)
      c.shadowColor='#3514019e';c.shadowBlur=12;c.shadowOffsetY=8
      c.fillStyle='#fff6e0';c.fillRect(-w/2-12,-h/2-12,w+24,h+24)
      c.shadowColor='transparent'
      c.drawImage(img,-w/2,-h/2,w,h)
      for(const s of [-1,1]){
        c.fillStyle='#792315';c.beginPath();c.arc(s*(w/2-17),-h/2+12,8,0,Math.PI*2);c.fill()
        c.fillStyle='#ffcc6c';c.beginPath();c.arc(s*(w/2-17)-2,-h/2+10,3,0,Math.PI*2);c.fill()
      }
      c.restore()
    }
    place(old,281,219,421,-.053)
    place(now,573,551,499,.029)
    c.textAlign='center';c.textBaseline='middle'
    const line=(text,x,y,n,color)=>{
      c.fillStyle=color;c.font='800 '+n+'px STKaiti, Kaiti SC, serif';c.fillText(text,x,y)
    }
    line('一九八八',674,190,56,'#8c1b0e')
    line('老牛圈村',674,264,40,'#542e16')
    line('今 年',174,478,54,'#8c1b0e')
    line('正月十五',174,544,38,'#542e16')
    c.fillStyle='#aa1d12';c.fillRect(131,600,86,86)
    line('福',174,645,62,'#ffd891')
    c.restore()
    map.needsUpdate=true
    frame.hung=source
  }
  old.onload=now.onload=ready
  old.src=oldPhoto;now.src=source
}
