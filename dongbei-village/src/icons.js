const art=(content,cls='',area='0 0 64 64')=>'<svg class="'+cls+'" viewBox="'+area+'" fill="none" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+content+'</svg>'
export const logo=art(`
<path fill="#24384e" stroke="#152b3d" stroke-width="5" d="M32 9v16M5 54l15-25 6 7 10-16 23 34z"/>
<path d="M32 8v18" stroke="#f9d17c" stroke-width="3"/>
<path d="M32 5l22 6-22 7z" fill="#ff5847" stroke="#1b3140" stroke-width="2.5"/>
<path d="M3 54l17-26 17 26z" fill="#71aab3"/><path d="M20 28v26h17z" fill="#397084"/>
<path d="M9 54l25-36 26 36z" fill="#96c9df"/><path d="M34 18l-5 36h31z" fill="#487285"/>
<path d="M22 35l12-17 13 18-10-3-4 6-4-6zM13 39l7-11 5 8-4-1-3 5-2-3z" fill="#fff"/>
<path d="M4 51l9-4 11 3 11-6 10 4 6-3 9 8v2H4z" fill="#9fda42"/>
<path d="M4 54l22-1 13-4 9 3 7-1 5 4H4z" fill="#449746"/>`,'logo')
export const coin=art(`<path d="M56 30v7a24 24 0 0 1-48 0v-7" fill="#f87b14" stroke="#492a20" stroke-width="5"/>
<circle cx="32" cy="28" r="24" fill="#ffca25" stroke="#60350f" stroke-width="3"/>
<circle cx="32" cy="28" r="17.5" fill="#f39614" stroke="#ffe77c" stroke-width="2"/>
<path fill="#fff187" d="M32 13l4.8 9.4 10.2 1.5-7.4 7.3 1.7 10.3-9.3-5-9.3 5 1.7-10.3-7.4-7.3 10.2-1.5z"/>
<path stroke="#fff8bd" stroke-width="4" d="M13 21A20 20 0 0 1 29 7M48 42l2-3"/>`,'coin')
const ice='#dcf5ff'
export const sound=off=>art(`<path fill="${ice}" d="M6 23h11l16-13v44L17 41H6z"/><path stroke="${ice}" stroke-width="5.5" d="${off?'M43 24l15 16M58 24L43 40':'M42 21q9 10 0 22M49 12q18 20 0 40'}"/>`)
export const gear=art(`<path fill="${ice}" fill-rule="evenodd" d="M26 4h12l2 7 5 2 7-3 7 9-4 6 2 5 6 4-3 11-8 0-4 4-1 8-11 3-4-6h-4l-6 6-10-6 2-7-4-5-7-1-1-12 7-3 2-6-3-6 9-7 6 4 3-1zM43 32a11 11 0 1 0-22 0 11 11 0 1 0 22 0"/>`)
export const lock=art(`<path d="M18 31V21a14 14 0 0 1 28 0v10" stroke="#132533" stroke-width="14"/><path d="M18 31V21a14 14 0 0 1 28 0v10" stroke="#fff0b8" stroke-width="7"/><rect x="9" y="26" width="46" height="33" rx="7" fill="#ffc443" stroke="#142938" stroke-width="5"/><path d="M16 32h31" stroke="#fff690" stroke-width="4"/><path d="M32 40v9" stroke="#7f4423" stroke-width="7"/>`,'lock')
export const shop=art(`<g stroke="#4d281c" stroke-width="3"><path fill="#d47930" d="M10 25h44v29H10z"/><path fill="#583938" d="M16 29h32v17H16z"/>
<path d="M14 9h36l10 17H4z" fill="#fc5937"/><path d="M4 26h56q-3 12-11 5-6 6-12 0-5 6-11 0-6 6-11 0Q4 37 4 26" fill="#e5372a"/>
<path d="M24 10h7l-2 16H16zM36 10h7l6 16H38z" fill="#fffcec" stroke="none"/>
<path fill="#fffcde" stroke="none" d="M16 26h12q-1 11-12 4zm22 0h11q0 10-11 4z"/>
<path d="M7 45h50v9H7z" fill="#ffc54d"/><path d="M18 39h10v6H18z" fill="#91e56a"/><path d="M34 43l5-7 6 7z" fill="#64cdfc"/>
</g>`,'stall')
export const mouse=right=>art(`<rect x="13" y="4" width="38" height="56" rx="18" stroke="white" stroke-width="4"/><path d="M32 5v24M15 29h34" stroke="#fff" stroke-width="4"/><path fill="#ffcf40" d="${right?'M35 8q14 3 13 18H35z':'M29 8q-14 3-13 18h13z'}"/>`,'mouse')
export const close=art('<path d="M16 16l32 32m0-32L16 48" stroke="white" stroke-width="7"/>')
export const jump=art('<path d="M13 31l19-19 19 19M32 14v38" stroke="white" stroke-width="7"/>')
export const home=art('<path d="M10 28a22 22 0 1 1 5 19M8 12v18h18" stroke="white" stroke-width="6"/>')
const tool=s=>art('<g stroke="#162837" stroke-width="2.9">'+s+'</g>','tool-art')
const stick=`<rect x="26.9" y="13.5" width="10.2" height="47" rx="4" fill="#bd632f"/><path d="M30.5 30v25" stroke="#ffb963" stroke-width="3"/><rect x="25.5" y="42" width="13" height="6.5" rx="1.5" fill="#ffcb39" stroke-width="2.2"/>`
export const toolArt=[
  tool(`<g transform="rotate(40 32 32)"><path d="M30 49V31c-6-2-11-7-11-14 0-7 6-15 13-15s13 8 13 15c0 7-5 12-11 14v18z" fill="#b8d6e4"/>
<path d="M23 20Q20 12 29 7" stroke="#fff" stroke-width="4.5"/>
<path d="M40 13q4 12-9 14" stroke="#61829a" stroke-width="4"/>
<rect x="26.2" y="38" width="11.6" height="24" rx="5" fill="#d67431"/><path d="M30 46v10" stroke="#ffd06a" stroke-width="2.4"/>
<rect x="25.6" y="36" width="12.8" height="7.2" rx="2" fill="#ffcd36"/></g>`),
  tool(`<g transform="rotate(39 32 32)">${stick}<path d="M15 30V14L32 2l17 12v16z" fill="#9dbdcc"/>
<path d="M32 4v25H17V15" fill="#dae8eb" stroke="none"/><path d="M19 16L32 7l12 9" stroke="#fff" stroke-width="3"/>
<path d="M32 17v16M16 29h32" stroke="#385368" stroke-width="4"/></g>`),
  tool(`<g transform="rotate(42 32 32)">${stick}<path d="M3 30Q6 10 32 9q25 1 29 21-13-12-29-10T3 30z" fill="#ef9322"/>
<path d="M10 20Q30 5 51 18" stroke="#fff090" fill="none"/>
<rect x="25" y="5" width="14" height="20" rx="3" fill="#754626"/><rect x="28" y="9" width="8" height="11" fill="#ffd44f" stroke="none"/></g>`),
  tool(`<g transform="rotate(39 32 32)"><path d="M32 0l10 30H22z" fill="#dbe7f9"/>
<path d="M24 15l13-4M22 22l18-5M22 28l19-4" stroke="#526581" stroke-width="4"/>
<rect x="25" y="42" width="14" height="20" rx="4" fill="#6b8198"/><rect x="16" y="25" width="32" height="26" rx="6" fill="#ff9315"/><rect x="19" y="24" width="26" height="9" rx="2" fill="#ffdf4f"/>
<path d="M25 38l-3 6m12-6-3 6m12-6-3 6" stroke-width="4"/></g>`),
  tool(`<g transform="rotate(42 32 32)"><rect x="24" y="36" width="16" height="26" rx="5" fill="#53477f"/><rect x="17" y="9" width="30" height="42" rx="6" fill="#8660ea"/><rect x="25" y="5" width="14" height="38" fill="#13c5ef"/><path d="M27 19h10m-10 8h10m-10 8h10" stroke="#a7fffe"/><rect x="14" y="6" width="36" height="10" rx="4" fill="#bbc0ff"/><rect x="14" y="40" width="36" height="9" rx="3" fill="#b6aaff"/><path d="M22 5V2h20v3" fill="#51f5ff"/></g>`)
]
