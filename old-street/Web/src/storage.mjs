// Single journey slot. Trial sessions and tickets never write this slot.
const key='jiangqiao.web.1'
export function readSettings(){
  try{return JSON.parse(localStorage.getItem(key)||'{}')||{}}catch{return {}}
}
export function storeSettings(value){
  try{localStorage.setItem(key,JSON.stringify(value));return true}catch{return false}
}
export class Journey {
  constructor(){this.snapshot=null;this.status='opening';this.db=null;this.sequence=0}
  async open(){
    try{
      const db=await new Promise((ok,fail)=>{
        const req=indexedDB.open('yikou-old-street',1)
        req.onupgradeneeded=()=>req.result.createObjectStore('journey')
        req.onerror=()=>fail(req.error);req.onblocked=()=>fail(new Error('请关闭其他旧版窗口'))
        req.onsuccess=()=>ok(req.result)
      })
      this.db=db
      db.onversionchange=()=>{db.close();this.db=null;this.status='memory'}
      const snapshot=await new Promise((ok,fail)=>{
        const req=db.transaction('journey').objectStore('journey').get('main')
        req.onsuccess=()=>ok(req.result);req.onerror=()=>fail(req.error)
      })
      if(snapshot?.data instanceof Uint8Array&&snapshot.data.length>16)this.snapshot=snapshot
      this.status='ready'
    }catch{this.status='memory'}
    return this.snapshot
  }
  capture(engine){
    if(engine.mode)return false
    const data=engine.save()
    if(!data)return false
    const s=engine.state
    this.snapshot={data,body:engine.text(0),n:s[2],time:s[0],size:s[1],when:Date.now()}
    if(!this.db){this.status='memory';return true}
    try{
      const generation=++this.sequence
      this.status='saving'
      const tx=this.db.transaction('journey','readwrite')
      tx.objectStore('journey').put(this.snapshot,'main')
      tx.oncomplete=()=>{if(this.sequence===generation)this.status='written'}
      tx.onabort=tx.onerror=()=>{if(this.sequence===generation)this.status='memory'}
    }catch{this.status='memory'}
    return true
  }
}
