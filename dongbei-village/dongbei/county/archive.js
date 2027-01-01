// Save only material loss. Original meshes, poses and colliders are
// reconstructed from the same local scenery definitions on the next load.
// Version two records when the buildings were placed. Sleep changes the
// snowpack immediately, but existing structures keep their original floor.
const version=2
export function pack(b){
  if(!b||b.ids.length===b.size)return null
  if(b.savedAt===b.revision)return b.encoded
  const bytes=new Uint8Array(Math.ceil(b.ids.length/8))
  for(let i=0;i<b.ids.length;i++)if(!b.data[b.ids[i]])bytes[i>>3]|=1<<(i&7)
  let raw=''
  for(let i=0;i<bytes.length;i+=16384)raw+=String.fromCharCode(...bytes.subarray(i,i+16384))
  b.savedAt=b.revision
  return b.encoded=[b.zone.id,b.ids.length,btoa(raw)]
}
export function snapshot(sites,day=0,legacy=false){
  const masks=[]
  for(const z of sites){
    const value=z.body?pack(z.body):z.mask
    if(value)masks.push(value)
  }
  return masks.length?{version,day,legacy,masks}:null
}
export function validCounty(state,all,day=1000000){
  if(state==null)return true
  if(state.version===1){
    if(Object.keys(state).length!==2)return false
  }else if(state.version!==version||Object.keys(state).length!==4||typeof state.legacy!=='boolean'||
      !Number.isInteger(state.day)||state.day<0||state.day>day)return false
  if(!Array.isArray(state.masks)||state.masks.length>1024)return false
  let length=0
  const seen=new Set()
  for(const row of state.masks){
    if(!Array.isArray(row)||row.length!==3)return false
    const [id,n,s]=row
    if(!Number.isInteger(id)||id<0||id>=1024||seen.has(id)||all&&(!all[id]||all[id].cable))return false
    if(!Number.isInteger(n)||n<1||n>2200000||typeof s!=='string'||s.length!==4*Math.ceil(n/24))return false
    length+=n
    if(length>12000000)return false
    seen.add(id)
    try{
      const bytes=atob(s),extra=bytes.length*8-n
      if(extra<0||extra>7||btoa(bytes)!==s||extra&&bytes.charCodeAt(bytes.length-1)>>(8-extra))return false
    }catch{return false}
  }
  return true
}
// In the original farmhouse, the two rows of drying crops contributed
// 306 cells to the building. They are now loose props. These [start,count]
// runs are the sorted old mask positions absent from the rebuilt grid.
// No timber, wall or shared cell changed coordinates. Never reinterpret
// a mask from a different floor plan.
const storedCrops=[
  [152688,1],[152755,1],[152822,5],[152893,7],[152966,8],[153040,10],[153116,11],
  [153193,12],[153271,12],[153365,10],[153457,22],[153483,14],[153501,13],
  [153518,13],[153535,13],[153552,13],[153570,6],[153586,6],[153594,5],
  [154846,122],[154970,2]
]
export function unpack(b,entry,prior){
  if(!entry||entry[0]!==b.zone.id)return
  const ids=prior||b.ids
  if(prior&&entry[1]!==prior.length)return
  const older=entry[1]!==ids.length
  if(older&&!(b.zone.own&&entry[0]===0&&entry[1]===159936&&b.ids.length===159630&&
    b.w===124&&b.h===77&&b.d===92))return
  const data=atob(entry[2]),loss=[]
  let next=0
  for(let i=0,j=0;i<ids.length;i++,j++){
    if(older&&j===storedCrops[next]?.[0])j+=storedCrops[next++][1]
    if((data.charCodeAt(j>>3)>>(j&7))&1&&(!prior||b.data[ids[i]]))loss.push(ids[i])
  }
  if(!loss.length)return
  return b.remove(loss)
}
