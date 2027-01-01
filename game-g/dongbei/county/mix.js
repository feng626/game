// A whole roof can create hundreds of contacts within a tenth of a second.
// Keep the loudest contact in each material family, with gain contributed
// by the softer neighbours. Tool strikes, pickups and player actions remain
// immediate. The original events still drive every impulse and particle.
function family(e){
  switch(e.type){
    case 'knock':
      if(e.soft)return 'powder'
      if(e.material==='tin'||e.material==='metal')return 'metal'
      if(['pane','china','ice'].includes(e.material))return 'hard'
      return 'solid'
    case 'landSnow':return 'snow'
    case 'landPiece':return 'bits'
    case 'tapSurface':return e.kind==='water'&&e.spread!=null?'splash':null
    case 'fracture':
      if(!e.secondary)return null
      return e.material==='wood'?'snap':e.material==='china'||e.material==='pane'?'glazing':'break'
    case 'cave':return e.material==='ice'?'ice':e.material==='wood'?'timber':e.material==='brick'?'masonry':'loose'
  }
}

const gaps={powder:.109,metal:.081,hard:.103,solid:.069,snow:.148,bits:.093,splash:.192,
  snap:.15,glazing:.203,break:.096,ice:.105,timber:.125,masonry:.151,loose:.137}

export function impactMix(){
  const recent=new Map(),queue=new Map()
  let suppress=-1
  function apply(g,list,time,emit){
    if(!list.length)return
    const ear=g.viewer
    queue.clear()
    for(const e of list){
      const key=family(e)
      if(!key){
        if(e.type==='shock'||e.type==='tapSurface'&&e.hammer)suppress=time+.097
        emit(g,e)
        continue
      }
      let score=e.vol??e.spread??e.volume??e.weight??Math.sqrt(e.number||1)
      if(e.x!=null){
        const d=Math.hypot(ear.x-e.x,ear.z-e.z)
        if(d>(e.type==='cave'?56:26))continue
        score/=1+.068*d
      }
      const next=queue.get(key)
      if(!next){queue.set(key,{e,score,sum:score*score});continue}
      next.sum+=score*score
      if(score>next.score){next.e=e;next.score=score}
    }
    for(const [key,voice] of queue){
      const {e,score,sum}=voice
      const prior=recent.get(key)
      if(prior){
        const wait=time-prior.time
        // A much louder crash may interrupt a quieter object in this band.
        if(wait>=0&&wait<gaps[key]&&(wait<.031||score<prior.score*2.36))continue
      }
      recent.set(key,{time,score})
      if(e.type==='knock'){
        const gain=Math.min(1.31,Math.pow(sum/Math.max(.0001,score*score),.137))
        emit(g,{...e,vol:Math.min(.86,e.vol*gain*(time<suppress?.49:1))})
      }else emit(g,e)
    }
  }
  return {apply}
}
