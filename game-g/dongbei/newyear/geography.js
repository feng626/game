// A year in the Lu family's yard. Coordinates re-use the village's local
// metre grid. Positive z is south. Face labels are read looking north.
export const house={x:14,z:3.61}
export const gate={x:6.6,z:10.38}
export const table={x:13.19,z:10.42}
export const shed={x:12.22,z:21.7}
export const tin={x:13.51,z:23.69}
export const elder={x:7.747,z:11.30}
export const lot={x:26.2,z:30.7}
export const stall={x:18.72,z:-126.95}
export const booth={x:25.37,z:-125.69}
export const flag={x:21.91,z:-127.1}
export const late={x:14.42,z:8.11}
export const grounds={x:20.44,z:-128.71}
export const danceFloor={x:21.42,z:34.68}
export const prizes=[[-1.08,.54,1],[.12,.7,0],[1.21,.41,2],[-.86,-.7,4],[.36,-.57,3],[1.4,-.95,5]]
export const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
export function face(g,p,h=1.15){
  g.yaw=Math.atan2(p.x-g.x,g.z-p.z)
  g.pitch=Math.atan2((p.y??g.snow.height(p.x,p.z))+h-g.eye,Math.max(.06,dist(g,p)))
  g.sight()
}
export function focus(g,x,z,p,h=1.15,tool){
  g.to({x,z})
  g.tracking=g.neighbors.tracking=-1;g.autoTrack=false;g.slowTime=false
  if(tool!=null){g.equip(tool);g.maul=false}
  g.auto=false;g.hold=0;g.bufferedSwing=null;g.swapped=0;g.reelGuard=0
  if(p)face(g,p,h)
  g.fire('vehicle');g.fire('save')
}
