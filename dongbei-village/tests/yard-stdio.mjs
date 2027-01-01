// On macOS helpers can inherit a headless browser's output descriptors.
// The parent Chrome process is already gone, but Node's child "close"
// event still waits for EOF on the inherited pipes. Playwright waits for
// this event to clean up its profile. Only release drained test pipes
// after a confirmed process exit. Execution and exit codes are untouched.
import {subscribe} from 'node:diagnostics_channel'

if(process.platform==='darwin')subscribe('child_process',({process:child})=>{
  child.once('spawn',()=>{
    const args=child.spawnargs
    if(!args?.includes('--remote-debugging-pipe')||!args.includes('--headless')||
      !args.some(a=>a.startsWith('--user-data-dir=')&&a.includes('playwright_chromiumdev_profile-')))return
    let timer
    child.once('close',()=>clearTimeout(timer))
    child.once('exit',()=>{
      timer=setTimeout(()=>{
        const open=[]
        child.stdio.forEach((s,i)=>{
          if(!s||s.destroyed||s.readableLength||s.writableLength)return
          open.push(i)
          s.destroy()
        })
        if(open.length)console.warn('Released drained test pipes after Chrome exit',open)
      },1600)
      timer.unref()
    })
  })
})
