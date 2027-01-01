export default async({page,shot})=>{
 console.log(await page.evaluate(()=>{
 let trees=[],walls=[]
 const filter=(x,z)=>x< -11&&x> -34&&z< -90&&z>-116
 for(let w of sz.scene.children){
   if(w.userData.reduced&&w.name==='树冠'){
     for(let i=0;i<w.count;i++){
       let m=w.instanceMatrix.array,p=[m[i*16+12],m[i*16+14],m[i*16+5]*9.626]
       if(filter(...p))trees.push(p.map(x=>+x.toFixed(2)))
     }
   }
 }
 for(let [across,a,b,c,d,h] of sz.air.occluders){
   if(across&&filter((c+b)*.5,a)||!across&&filter(a,(b+c)*.5))walls.push([+across,a,b,c,h].map(x=>+x.toFixed(2)))
 }
 return JSON.stringify({trees,walls})
 }))
}
