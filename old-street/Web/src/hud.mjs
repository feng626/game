export const $=id=>document.getElementById(id)
export const measure=length=>length<1?(length*100).toFixed(1)+' cm':(length<10?length.toFixed(2):length.toFixed(1))+' m'
export const clock=seconds=>{let n=Math.floor(Math.max(0,seconds));return Math.floor(n/60)+'∶'+String(n%60).padStart(2,'0')}
export const text=(id,value)=>{const el=$(id),v=String(value);if(el.textContent!==v)el.textContent=v}
const meter=(id,x)=>$(id).style.setProperty('--amt',String(Math.max(0,Math.min(1,x))))
const reveal=(id,on)=>{if($(id).hidden===!!on)$(id).hidden=!on}
const pulse=(id,frames,duration)=>$(id).animate?.(frames,{duration,easing:'ease-out'})
export function notice(value,duration=1850){
  clearTimeout(notice.timer)
  $('toast').hidden=!value;text('toast',value)
  if(value)notice.timer=setTimeout(()=>$('toast').hidden=true,duration)
}
export class HUD {
  constructor(app){this.app=app;this.reset()}
  reset(){
    this.body=-1;this.meals=-1;this.lastCount=-1;this.message='';this.since=-99
    this.changed=-99;this.hint='';this.stamp=0
    $('biteFX').replaceChildren();$('change').hidden=true;$('notice').hidden=true
    $('objectivePoint').hidden=true;$('coach').hidden=true
  }
  coach(content){
    if(content!==this.hint){
      this.hint=content
      $('coach').innerHTML=content
    }
    reveal('coach',!!content)
  }
  update(s){
    const app=this.app,g=app.game,p=app.pref
    const mode=g.mode,race=mode>0&&mode<100,ticket=mode>=100,phone=app.isTouch
    const t=s[0],body=s[8],n=ticket?s[30]:mode===2?s[42]:s[2]
    if(p.hidden){this.body=body;this.meals=n;return}
    const stage=race?g.text(9,mode-1):ticket?g.text(13,mode-100):s[20]<0?'江桥修理铺':s[79]?'灯火老街':s[48]?'云端航线':s[92]?'江桥渡口':'江桥老街'
    let objective=g.text(2)||g.text(4)
    if(ticket&&s[97]){
      if((mode===105||mode===107)&&s[103]>0)objective+=' '+s[102]+'/'+s[103]
      else if(mode===101)objective=g.text(12,s[29])+' · '+objective
    }
    text('objective',objective)
    text('stage',s[97]?String(s[29]+1).padStart(2,'0')+' · '+g.text(12,s[29]):stage)
    text('time',race?(mode===2?Math.ceil(Math.max(0,60-s[41]/120))+' 秒':clock(s[41]/120)):ticket?(mode===104||mode===108?clock(Math.ceil(s[100])):'★ '+s[33]+' / 10'):'')
    text('bodyTitle',g.text(0));text('measure',measure(s[1]))
    text('abilityText',g.text(1).replace(/^B\s*/,'B · '))
    meter('charge',s[15])
    $('charge').classList.toggle('ready',!!s[89])
    if(this.body!==body){
      const first=this.body<0
      this.body=body
      if(!first){
        this.changed=t
        $('skin').src='art/body'+body+'.webp'
        text('shape',g.text(0))
        if(!p.calm)pulse('change',[{transform:'translateX(-50%) translateY(-8px) scale(.88)',opacity:0},{transform:'translateX(-50%) scale(1.05)',opacity:1},{transform:'translateX(-50%) scale(1)',opacity:1}],325)
      }
    }
    const change=t-this.changed<1.28
    reveal('change',change)
    if(n!==this.meals){
      if(this.meals>=0&&n>this.meals&&!p.calm){
        pulse('meals',[{transform:'scale(1)'},{transform:'scale(1.38)',color:'#ffa843'},{transform:'scale(1)'}],215)
        this.burst(s,n-this.meals)
      }
      this.meals=n;text('meals',n)
    }
    const chain=s[12]>=3&&s[14]>0
    reveal('combo',chain)
    if(chain){
      text('chain',s[12]+' 连吞')
      meter('chainLine',s[14]/1.67)
      if(s[12]!==this.lastCount&&!p.calm)pulse('chain',[{transform:'scale(1.17) rotate(-4deg)'},{transform:'scale(1)'}],210)
      this.lastCount=s[12]
    }
    let msg=g.text(3)
    if(msg&&objective.includes(msg))msg=''
    if(phone)msg=msg.replace(/按住 J/g,'按住「咬」').replace(/按 J/g,'点「咬」').replace(/按 B/g,'点闪电').replace(/按空格/g,'点「跳」').replace(/按住 K/g,'按住「夹」')
    if(msg!==this.message){this.message=msg;this.since=t;text('notice',msg)}
    const showing=!!msg&&t-this.since<3.45&&!change
    reveal('notice',showing)
    $('hud').classList.toggle('inStation',!!s[97])
    let coach=''
    if(!ticket&&!race&&s[20]<0&&s[46]<7.8&&s[24]<4){
      if(phone)coach='左手向前推，右手按住「咬」'
      else if(s[61]<0)coach='按住 <kbd>W</kbd> + <kbd>左键</kbd> 咬开布网'
      else coach='<kbd>W A S D</kbd> 移动　长按 <kbd>左键</kbd> 或 <kbd>J</kbd> 连咬'
    }else if(race&&!s[86])coach=phone?'推动摇杆开始挑战':g.text(10,mode-1)+'　<kbd>W</kbd> 起步'
    else if(ticket&&s[34]<3&&!phone)coach='<kbd>W A S D</kbd> 移动　<kbd>J</kbd> 吞噬　<kbd>B</kbd> 特技'
    if(!coach&&!showing&&s[94])coach='沿碎块落下的位置再咬一口'
    this.coach(coach)
    $('hud').classList.toggle('withCoach',!!coach)
    this.marker(s,p)
  }
  marker(s,p){
    const visible=p.guide&&s[80]&&s[84]>Math.max(.36,s[1]*.87)&&(s[28]||s[20]>=0)&&!s[96]
    reveal('objectivePoint',visible)
    if(!visible)return
    if(s[97]&&Math.abs(s[85])<.58&&s[84]<5){
      reveal('objectivePoint',false);return
    }
    const el=$('objectivePoint')
    const on=s[83]>.01&&s[81]>.088&&s[81]<.912&&s[82]>.17&&s[82]<.83
    let x,y
    if(on){x=s[81];y=Math.max(.225,s[82]-.07)}
    else{x=s[85]<0?.075:.925;y=.45}
    el.style.transform='translate('+Math.round(x*innerWidth)+'px,'+Math.round(y*innerHeight)+'px) translate(-50%,-100%)'
    el.className=on?'':x<.5?'toLeft':'toRight'
    text('pointLabel',this.app.game.text(17)+(s[84]>5?' '+Math.round(s[84])+'m':''))
  }
  burst(s,k){
    const now=performance.now()
    if(now-this.stamp<105||s[78]<=0||s[76]<.14||s[76]>.86)return
    this.stamp=now
    const el=document.createElement('b')
    el.textContent='+'+k
    el.style.left=100*s[76]+'%';el.style.top=Math.min(78,100*s[77]-4)+'%'
    $('biteFX').append(el)
    el.addEventListener('animationend',()=>el.remove(),{once:true})
    if($('biteFX').childNodes.length>6)$('biteFX').firstChild.remove()
  }
}
