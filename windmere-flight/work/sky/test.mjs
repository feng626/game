import {build} from 'esbuild'
import {createRequire} from 'node:module'
// Use the same bundler and the same flight, airspace and terrain modules as
// the browser. No graphics driver or global npm tools required.
const {outputFiles}=await build({
 entryPoints:['tests/flight.js'],bundle:true,write:false,platform:'node',
 format:'cjs',target:'node20',loader:{'.jpg':'dataurl','.mp3':'dataurl'},
 minify:false,legalComments:'none'
})
new Function('require',outputFiles[0].text)(createRequire(import.meta.url))
