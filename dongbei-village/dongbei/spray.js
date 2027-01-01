// Direct impacts eject chips from the actual point of contact.
// Keep the fragment density proportional to the material actually removed.
export function trailParticles(g,e,rnd,add){
  if(e.type==='pack'||e.type==='landSnow'){
    const f=e.type==='pack'?.393:Math.min(1.05,.254+e.volume*3.72)
    const weight=e.weight||0,track=e.track
    // Use the pre-impact motion of the actual contact point, including
    // spin. The powder drifts with it and larger chips travel ballistically.
    const n=Math.round((30+17*weight)*f)
    for(let i=0;i<n;i++){
      const at=track?.length?track[i%track.length]:e
      const t=6.283*rnd(),s=(.21+2.54*rnd())*f
      const mist=i%5===0,v=(.44+.56*rnd())*f
      const vx=Math.cos(t)*s+v*(e.driftX||0),vz=Math.sin(t)*s+v*(e.driftZ||0)
      add(mist?'cloud':'chip',at.x,at.y+.059,at.z,vx,(.48+2.41*rnd())*f*(mist?.77:1+.25*weight),vz,
        mist?(.117+rnd()*.136)*(1+1.45*weight):.01+rnd()*.026,
        .334+rnd()*.245+(mist?.483*weight:0),mist?1.76:.783)
    }
  }
  if(e.type==='iceFall'){
    for(let j=0;j<23;j++){
      const t=rnd()*6.283,a=.135+rnd()*1.56,cloud=j%8===0
      add(cloud?'cloud':'shard',e.x,e.y,e.z,Math.sin(t)*a,rnd()*(cloud?1.07:2.16),Math.cos(t)*a,
        cloud?.245+rnd()*.304:.014+rnd()*.027,.172+rnd()*.399,cloud?1.63:.15)
    }
  }
  if(e.type==='tapSurface'||e.type==='split'){
    if(e.kind==='water'||e.bore&&e.final){
      const scale=e.spread??1,range=Math.sqrt(scale)
      for(let i=0;i<Math.ceil(7+34*scale);i++){
        const a=6.283*rnd(),v=rnd()*1.69*range
        add('shard',e.x,e.y+.03,e.z,Math.cos(a)*v,(1.14+3.29*rnd())*range,Math.sin(a)*v,.006+.01*rnd(),.381,.061)
      }
      if(e.kind==='water')return
    }
    const ice=['pond','frost','ice'].includes(e.kind),wood=['wood','round','crate','log'].includes(e.kind)
    const powder=e.kind==='snow'||e.kind==='powder',hard=e.kind==='metal'
    const n=e.drill?(hard?10:ice?12:wood?7:8):ice?(e.final?68:31):powder?43:wood?e.final?42:17:13
    for(let j=0;j<n;j++){
      const t=ice?(j%12===0?'cloud':j%3?'frazil':'shard'):
        wood?(j%8?'wood':'fiber'):hard?'spark':powder?(j%5?'chip':'cloud'):'grit'
      const haze=t==='cloud'||t==='fiber'
      // Chips peel off to either side of the cutting edge. The fine
      // dust first follows the same fan but loses speed in the air.
      const a=wood||ice?g.yaw+Math.PI*(j%2+.5)+(rnd()-.5)*1.733:rnd()*6.283
      const speed=(.44+rnd()*2.63)*(e.heavy?1.25:.91)*(haze?.46:1)
      const [x,y,z]=e.n||[0,.46,0]
      const size=haze?powder?.16+rnd()*.23:.066+rnd()*.087:
        .005+rnd()**2*(ice?.018:wood?.021:hard?.005:.015)
      const ttl=haze?.287+rnd()*.176:wood?2.68+rnd()*.87:powder?.52:ice?.83:hard?.21:.27
      add(t,e.x+x*.037,e.y+y*.037,e.z+z*.037,Math.sin(a)*speed+x*.812,
        (.2+rnd()*2.91+y*.75)*(haze?.31:1),Math.cos(a)*speed+z*.812,size,ttl,haze?3.75:.096)
    }
  }
  if(e.type==='chop'&&e.count){
    const t=g.trees[e.stem]
    // Knocking the trunk frees some of the snow caught by the lower boughs.
    if(t&&e.kind==='tree'&&(e.count<=2||e.heavy||e.final))for(let i=0;i<(e.heavy?62:27);i++){
      const a=rnd()*6.283,r=.38+rnd()*(t.kind?.89:1.52)
      const mist=i%7===0
      add(mist?'cloud':'grain',t.x+Math.cos(a)*r,e.y+2.48+rnd()*1.4,t.z+Math.sin(a)*r,
        rnd()*.75-.29,-.93-rnd()*2.41,rnd()*.38-.19,mist?.124+rnd()*.31:.01+rnd()*.026,
        .79+rnd()*.26,mist?.51:.86)
    }
    for(let i=0;i<(e.final?47:g.drill?8:e.heavy?33:19);i++){
      const along=.44+rnd()*1.92,across=(rnd()-.61)*5.4
      add('wood',e.x+(rnd()-.5)*.092,e.y+(rnd()-.5)*.094,e.z+(rnd()-.5)*.081,
        g.cos*across-g.sin*along,.28+rnd()*2.69,g.sin*across+g.cos*along,.008+rnd()**2*(e.heavy?.032:.024),5.84+rnd()*4.25)
    }
    for(let i=0;i<32;i++)add('grain',e.x,e.y+.02,e.z,(rnd()-.5)*3.3,.53+rnd()*1.6,(rnd()-.5)*3.1,.007+rnd()*.018,.163+rnd()*.29,1.7)
  }
}
