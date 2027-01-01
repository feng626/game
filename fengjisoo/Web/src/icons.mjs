// Bespoke small wayfinding marks, sharing the same outline as the station signs.
const paths={
  audio:'<path d="M3 9h4l5-4v14l-5-4H3z" fill="currentColor"/><path d="M16 8a5.4 5.4 0 0 1 0 8M19 5a10 10 0 0 1 0 14"/>',
  mute:'<path d="M3 9h4l5-4v14l-5-4H3z" fill="currentColor"/><path d="m16 9 6 6m0-6-6 6"/>',
  settings:'<path d="M9.4 5 10 2.7h4L14.7 5l2 .9 2.2-1.2 2.5 3.5-1.7 1.9.2 2.1 2 1.5-1.4 4-2.6-.2-1.6 1.3-.2 2.2H8l-.3-2.2-1.6-1.3-2.6.2-1.4-4 2-1.5.2-2.1-1.7-1.9 2.5-3.5 2.2 1.2z"/><circle cx="12" cy="12" r="3.4"/>',
  expand:'<path d="M4 10V5h5m6 0h5v5m0 4v5h-5m-6 0H4v-5"/>',
  shrink:'<path d="M4 9h5V4m6 0v5h5m0 6h-5v5m-6 0v-5H4"/>',
  help:'<circle cx="12" cy="12" r="9.5"/><path d="M9 9a3 3 0 1 1 4.3 2.7c-1 .5-1.3 1-1.3 2.1M12 17h.01"/>',
  play:'<path fill="currentColor" d="M7 4.6v14.8a.7.7 0 0 0 1.1.6l11.6-7.4a.7.7 0 0 0 0-1.2L8.1 4a.7.7 0 0 0-1.1.6Z"/>',
  pause:'<path stroke-width="4.5" d="M8 5v14m8-14v14"/>',
  flag:'<path d="M5 21V4C11 0 13 7 21 3v11c-7 4-10-3-16 1"/><path d="M6 4h4v5H6zm4 5h5v5h-5zm5-4h5v5h-5z" fill="currentColor" stroke="none"/>',
  ticket:'<path d="M2 8V5h20v4a3 3 0 0 0 0 6v4H2v-4a3 3 0 0 0 0-6z"/><path d="M15 6v1m0 4v2m0 4v1M8 12h3"/>',
  bolt:'<path d="M14 2 4 14h7l-2 8 11-13h-8z" fill="currentColor"/>',
  box:'<path d="M3 7q0-2 2-2l14-2q2 0 2 2v3L3 11zM3 15h18v3q0 2-2 2H5q-2 0-2-2zM7 11v2m4-3v2m4-3v2m4-3v2"/>',
  next:'<path d="m9 5 7 7-7 7"/>',
  close:'<path d="M6 6l12 12M6 18 18 6"/>',
  album:'<path d="M3 5q5-2 9 1 4-3 9-1v14q-5-2-9 1-4-3-9-1zM12 6v14M7 9h1m-1 4h1m8-4h1m-1 4h1"/>',
  pin:'<path d="M19.6 10c0 5.8-7.6 12-7.6 12s-7.6-6.2-7.6-12a7.6 7.6 0 1 1 15.2 0Z"/><circle cx="12" cy="10" r="2.6"/>',
  restart:'<path d="M5 8A8 8 0 1 1 4 15M4 3v6h6"/>',
  home:'<path d="m2 11 10-9 10 9m-18-1v11h6v-7h4v7h6V10"/>',
  left:'<path d="M20 12H4m7 7-7-7 7-7"/>',
  cross:'<circle cx="12" cy="12" r="7.5"/><path d="M12 1v5m0 12v5M1 12h5m12 0h5"/>',
  lock:'<rect x="5" y="10" width="14" height="11" rx="2"/><path d="M8 10V6a4 4 0 1 1 8 0v4m-4 4v3"/>',
  check:'<path d="m4 12 5 5L20 6"/>',
  medal:'<path d="m8 15-3 6 5-1 2-3 2 3 5 1-3-6"/><circle cx="12" cy="9" r="7"/><path d="m12 6 1 2 2 .3-1.5 1.5.3 2.2-1.8-1-1.8 1 .3-2.2L9 8.3l2-.3Z" fill="currentColor" stroke="none"/>',
  moon:'<path d="M21 14.3A9 9 0 0 1 9.7 3 9.1 9.1 0 1 0 21 14.3Z"/><path d="M17 3v5m-2.5-2.5h5"/>',
  photo:'<path d="m3 7 5-1 2-3h4l2 3 5 1v13H3Z"/><circle cx="12" cy="12.8" r="4"/>',
  clock:'<circle cx="12" cy="12" r="9"/><path d="M12 6v6l4 2"/>',
  train:'<rect x="5" y="3" width="14" height="15" rx="3"/><path d="M5 11h14M8 18l-3 3m11-3 3 3M9 14h.1m5.9 0h.1M12 4v7"/>',
  menu:'<path d="M4 6h16M4 12h16M4 18h16"/>'
}
export function icon(name){
  return '<svg aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round">'+(paths[name]||'')+'</svg>'
}
export function fillIcons(root=document){
  for(const el of root.querySelectorAll('[data-icon]'))el.innerHTML=icon(el.dataset.icon)
}
