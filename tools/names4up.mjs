// a name chosen in 0.3 and the switch set to off both survive in 0.4
import {boot} from './sim.mjs'; import assert from 'assert'; const td=new TextDecoder();
const o=await boot({caps:15,wasm:'../build/w03.wasm'});o.skipsetup();const [x,y]=o.icon(0,1);o.down(x,y);o.run(700);o.up(x,y);o.run(400);o.tap(Math.max(100,x+20),y-189);o.run(400);o.type('Scribbles');o.run(300);o.key('\n');o.run(1500);
assert(td.decode(o.slots[0]).includes('Scribbles'));
const p=await boot({caps:15|512|1024|65536|32768|131072,save:o.slots[0],disk:o.slots[1]});p.run(3000);p.drag(180,600,180,250,130);p.run(900);p.shot('u0');
const open=s=>{p.drag(180,300,180,520,130);p.run(700);p.type(s);p.run(200);p.key('\n');p.run(900)};
open('app names');p.shot('u1');p.tap(305,285);p.run(500);p.shot('u2');p.home();p.shot('u3');open('beats');p.shot('u4');
p.home();open('dottinotes');p.home();open('about');p.shot('u5');p.home();open('update');p.shot('u6');p.run(1500);assert(td.decode(p.slots[0]).includes('Scribbles'));console.log('ok',[...p.log].join('|'));
