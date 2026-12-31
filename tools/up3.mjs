// upgrades: 0.2 -> now and 0.3 stage A -> now. Notes, tasks, drawings and settings must survive
import {boot} from './sim.mjs'; import assert from 'assert'; import fs from 'fs';
const open=(p,s)=>{p.drag(180,300,180,520,130);p.run(700);p.type(s);p.run(200);p.key('\n');p.run(900)}; const td=new TextDecoder();
for(const [n,w] of [['0.2','../build/w02.wasm'],['0.3a','../build/w03a.wasm'],['0.3','../build/w03.wasm']]){ const o=await boot({caps:15,wasm:w});o.skipsetup();
 open(o,'Notes');o.tap(300,o.H-86);o.run(400);o.type('My shopping list');o.key('\n');o.type('eggs, milk');o.run(900);o.home();
 open(o,'Paint');o.drag(60,200,300,420,200);o.tap(310,67);o.run(900);o.home(); open(o,'To-do');o.tap(300,o.H-86);o.run(500);o.type('Buy cable');o.key('\n');o.run(300);o.tap(263,414);o.run(1500);
 const s=n==='0.2'?'g':n==='0.3'?'i':'h';const p=await boot({caps:15|512|1024|32768|131072,save:o.slots[0],disk:o.slots[1]});p.run(3000);p.shot(s+1);p.drag(180,600,180,250,130);p.run(900);
 open(p,'notes');p.shot(s+2);p.home();open(p,'gallery');p.shot(s+3);p.home();open(p,'files');p.shot(s+4);p.home();p.run(1500);const t=td.decode(p.slots[0]);for(const q of ['My shopping list','Buy cable'])assert(t.includes(q),q);console.log(n,o.slots[0].length,'->',p.slots[0].length,'files',o.slots[1].length,'->',p.slots[1].length); }
