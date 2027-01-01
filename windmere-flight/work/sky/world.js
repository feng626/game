import {noiseMap,landmass,mountains} from './terrain.js'
import {meadow} from './meadow.js'
import {forest,crags} from './forest.js'
import {vault} from './sky.js'
export {ground} from './terrain.js'

export function world(scene,air){
 const shade=forest(scene,air)
 const {shore,span}=landmass(scene,shade)
 mountains(scene);crags(scene,air);meadow(scene)
 return vault(scene,noiseMap(),shore,span)
}
