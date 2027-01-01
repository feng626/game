export default async({page})=>{
 console.log(await page.evaluate(()=>{
   const {scene,renderer,camera,lights}=sz
   const info={}
   scene.traverse(o=>{
     if(!o.geometry)return
     let k=o.name||o.parent?.name||'untitled'
     o.onBeforeRender=(ren,S,cam,geo,mat)=>{
       const kind=cam===camera?'view':cam.isOrthographicCamera?'depth':'mirror'
       const t=(geo.index?geo.index.count:geo.attributes.position.count)/3
       const data=info[k]??={view:0,depth:0,mirror:0,k,groups:[]}
       if(kind==='view')data.groups.push([+(t*(o.count||1)/1000).toFixed(),Math.round(geo.boundingSphere?.radius||0)])
       data[kind]+=t*(o.count||1)
     }
   })
   sz.tick(1/45,true)
   return Object.values(info).sort((a,b)=>b.view+b.mirror-a.view-a.mirror).slice(0,27).map(({view,depth,mirror,k,groups})=>[k,...[view,mirror,depth].map(x=>Math.round(x/1000)),groups.length,JSON.stringify(groups.slice(0,3))])
 }))
}
