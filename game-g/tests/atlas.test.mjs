import {test} from 'node:test'
import assert from 'node:assert/strict'
import {placeLabels} from '../dongbei/atlas.js'
import {roads} from '../dongbei/liaoning.js'
import {places} from '../dongbei/homestead.js'

test('names, aliases and markers never overlap at a landing or along the village circuit',()=>{
  const context={
    font:'',
    measureText(s){
      const em=this.font.includes('28px')?28:21
      return {width:[...s].reduce((v,c)=>v+em*(c===' '?.32:1),0)}
    }
  }
  const route=roads()
  const stops=[...places,...route.points]
  for(const viewer of stops)for(const souvenirs of [0,341,1023]){
    const nodes=placeLabels(context,{viewer,souvenirs})
    assert.equal(nodes.length,10)
    const neighbors=[{x:(viewer.x+88)*900/256-26,z:(viewer.z+200)*1010/296-26,w:52,h:52,label:'arrow'}]
    for(const a of nodes){
      assert.ok(a.x>=8&&a.z>=8&&a.x+a.w<=892&&a.z+a.h<=1002)
      for(const b of neighbors){
        assert.ok(a.x+a.w<=b.x||a.z+a.h<=b.z||b.x+b.w<=a.x||b.z+b.h<=a.z,
          a.label+' covers '+b.label+' at '+(viewer.name||viewer.s))
      }
      neighbors.push(a)
    }
  }
})
