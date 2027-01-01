(() => {
  const hosted=window.parent!==window&&window.name==='windmere-map'
  const local=location.protocol==='file:'
  const academy=!!document.querySelector('#opening')
  const splash=document.querySelector(academy?'#splash':'#loading')
  const send=code=>parent.postMessage('flight:'+code,local?'*':location.origin)
  function exit(){
    if(hosted)send('exit')
    else if(!local)location.replace('./')
    else location.replace(/(魔法学院|苏州水巷)\.html$/.test(decodeURI(location.pathname))?'./开始飞行.html':'./index.html')
  }
  function add(where,kind){
    const el=document.createElement('button')
    el.type='button'
    el.className='choose-map '+kind
    el.title='切换地图'
    el.setAttribute('aria-label','切换地图')
    el.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="m2.5 5 6-2.5 7 3 6-2.5v16l-6 2.5-7-3-6 2.5Z M8.5 2.5v16m7-13v16"/></svg><span>切换地图</span>'
    el.onclick=exit
    const parentNode=document.querySelector(where)
    if(kind==='map-top')parentNode.prepend(el)
    else parentNode.append(el)
  }
  if(academy){
    add('#options','map-top')
    add('#panel .paper','map-menu')
    add('#settings .paper','map-menu')
    for(const id of ['home','toHome'])document.getElementById(id).textContent='返回学院'
  }else{
    add('.tools','map-top')
    add('.sheet','map-menu')
  }
  addEventListener('keydown',e=>{
    if(e.target.closest?.('.choose-map')&&(e.key==='Enter'||e.key===' ')){
      e.stopImmediatePropagation();e.preventDefault()
      if(!e.repeat)exit()
    }
  },true)
  const observer=new MutationObserver(()=>{
    if(!splash.isConnected){
      observer.disconnect()
      if(hosted)requestAnimationFrame(()=>send('ready'))
    }else if(/失败|无法|未完成|WebGL/.test(splash.textContent)){
      observer.disconnect()
      if(hosted)send('error')
      else add('#'+splash.id,'map-menu')
    }
  })
  observer.observe(splash,{childList:true,subtree:true})
  observer.observe(splash.parentElement,{childList:true})
})()
