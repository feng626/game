// The HTML and this tiny entry point can paint before the physics engine,
// sound data and texture downloads complete on a cold connection.
import {arrival,trialMode} from './arrival.js'

const params=new URLSearchParams(location.search)
const trial=trialMode(params)
const retry=document.getElementById('retry')
const status=document.getElementById('boot')
arrival(trial,!!trial||params.has('drive'))
retry.addEventListener('click',()=>location.reload())
async function boot(){
  const src=document.getElementById('villageCode').href
  for(let i=0;i<3;i++){
    try{
      // A failed module import is cached by URL for the life of this page.
      if(!i)await import('./main.js')
      else await import(src+'?retry='+i)
      return
    }catch{
      if(i===2)break
      status.textContent='连接中断，正在重新载入游戏…'
      await new Promise(resolve=>setTimeout(resolve,i?1700:600))
    }
  }
  status.textContent='游戏程序未能下载，请检查网络连接。'
  retry.hidden=false
}
boot()
