import {boot} from './sim.mjs'; let r=5; const q=n=>{r=(r*1103515245+12345)&0x7fffffff;return (r>>8)%n};
const N=+(process.argv[2]||2500);
for(const [w,h] of [[360,620],[360,780]]){ const fs=await import("fs"); const o=await boot({w,h,caps:+(process.env.CAPS||15),save:process.env.S0?new Uint8Array(fs.readFileSync(process.env.S0)):null,disk:process.env.S1?new Uint8Array(fs.readFileSync(process.env.S1)):null}); if(process.env.S0)o.unlock(); else if(q(2))o.skipsetup();
 for(let i=0;i<N;i++){ const k=q(12); if(k<6)o.tap(q(360),q(o.H|0)); else if(k<9)o.drag(q(360),q(o.H|0),q(360),q(o.H|0),40+q(200)); else if(k<10){o.down(q(360),q(o.H|0));o.run(500);o.up(q(360),q(o.H|0))} else if(k<11)o.recents(); else o.home(); if(q(3)==0)for(let j=0;j<8;j++)o.key([8,10,32+q(90),0x151][q(4)]); if(q(200)==0)o.x.os_resize(w,h-(q(3)*40)); if(q(300)==0)o.x.os_resize(w,h);}
 o.x.os_resize(w,h);o.run(500); o.shot('monkey'+h);
 const p=await boot({w,h,save:o.slots[0],disk:o.slots[1]});p.run(4000);p.shot('monkeyb'+h);
 console.log([...o.log].join('|'),w,h,'ok, slowest frame',o.max.toFixed(1),'ms, saved',o.slots[0]?.length,o.slots[1]?.length); }
