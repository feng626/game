const $=id=>document.getElementById(id)
const maps=Array.from(document.querySelectorAll('.map'))
const lobby=$('lobby'),flight=$('flight'),help=$('help')
const siteTitle=document.title
const local=location.protocol==='file:'
let active=null,frame=null,watch=null
function highlight(button){
  for(const map of maps)map.classList.toggle('on',map===button)
}
function ready(){
  clearTimeout(watch)
  flight.classList.add('loaded')
  frame?.focus()
}
function release(){
  clearTimeout(watch)
  frame?.remove()
  frame=null
  flight.classList.remove('loaded')
}
function select(){
  if(!active)return
  if(history.state?.fromLobby) history.back()
  else{
    history.replaceState(null,'',location.href.split('#')[0])
    render()
  }
}
function render(){
  const map=maps.find(button=>'#'+button.id===location.hash)
  if(map===active)return
  const last=active
  release()
  active=map
  if(!map){
    document.title=siteTitle
    flight.hidden=true
    lobby.hidden=false
    if(last){last.focus({preventScroll:true});highlight(last)}
    return
  }
  help.close()
  const title=map.querySelector('strong').textContent
  document.title=title+' · 风栖学院'
  lobby.hidden=true
  flight.hidden=false
  $('message').textContent='正在载入'+title
  frame=document.createElement('iframe')
  frame.title=title
  frame.name='windmere-map'
  frame.allow='fullscreen; gamepad'
  frame.allowFullscreen=true
  frame.src='./'+map.id+(local?'.html':'')
  watch=setTimeout(()=>{
    $('message').textContent='场景载入较慢，请稍候或返回重试'
  },22000)
  flight.append(frame)
  frame.focus()
}
window.addEventListener('message',event=>{
  if(!frame||event.source!==frame.contentWindow||(!local&&event.origin!==location.origin))return
  if(event.data==='flight:ready')ready()
  if(event.data==='flight:exit')select()
  if(event.data==='flight:error'){
    release()
    $('message').textContent='载入失败，请启用 WebGL 2 和硬件加速后重试'
  }
})
for(const button of maps){
  button.addEventListener('pointerenter',e=>{if(e.pointerType==='mouse')highlight(button)})
  button.addEventListener('pointerleave',()=>highlight(null))
  button.addEventListener('focus',()=>highlight(button))
  button.addEventListener('blur',()=>highlight(null))
  button.onclick=()=>{
    if(active)return
    history.pushState({fromLobby:true},'','#'+button.id)
    render()
  }
}
$('guide').onclick=()=>help.showModal()
$('close').onclick=()=>help.close()
help.addEventListener('click',e=>{
  const r=help.getBoundingClientRect()
  if(e.target===help&&(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))help.close()
})
$('cancel').onclick=select
window.addEventListener('keydown',e=>{
  if(help.open||e.altKey||e.ctrlKey||e.metaKey)return
  if(active){
    if(e.key==='Escape'&&!flight.classList.contains('loaded'))select()
    return
  }
  const key=e.key
  if(['ArrowLeft','ArrowUp','ArrowRight','ArrowDown'].includes(key)){
    e.preventDefault()
    const target=maps[Number(key==='ArrowRight'||key==='ArrowDown')]
    target.focus();highlight(target)
  }else if(key==='Enter'&&document.activeElement===document.body){
    e.preventDefault();maps[0].focus()
  }else if(key==='?'){help.showModal()}
})
const dust=document.querySelector('.dust')
for(let i=0;i<41;i++){
  const b=document.createElement('b')
  b.style.left=(Math.random()*100)+'%'
  b.style.animationDelay=(-Math.random()*13)+'s'
  b.style.animationDuration=(8+Math.random()*6)+'s'
  dust.append(b)
}
window.addEventListener('popstate',render)
window.addEventListener('hashchange',render)
render()
