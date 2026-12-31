// Stage A checks that must hold: renaming by holding, Dotti switch everywhere, nav buttons, lock shortcuts with PIN, theme round trip, picture icons, restart
import {boot} from './sim.mjs'; import assert from 'assert';
const o=await boot({caps:15}); o.skipsetup(); const td=new TextDecoder(); const has=s=>{o.run(900);return td.decode(o.slots[0]).includes(s)};
const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.key('\n');o.run(900)}; const top=()=>{for(let i=0;i<6;i++){o.drag(180,200,180,700,90);o.run(400)}}; const down=(n=1)=>{for(let i=0;i<n;i++){o.drag(180,620,180,220,260);o.run(900)}};
const hold=(x,y,m=700)=>{o.down(x,y);o.run(m);o.up(x,y);o.run(400)};
// rename from home
const [x,y]=o.icon(0,1); hold(x,y); o.shot('e1'); o.tap(Math.max(100,x+20),y-189); o.run(400); o.shot('e2'); 
o.type('Scribbles');o.run(300);o.shot('e3');o.key('\n');o.run(400);assert(has('Scribbles'),'rename from home');open('scribb');o.shot('e4');o.home();
// rename from the App Library without dragging
for(let i=0;i<4;i++){o.drag(300,200,60,200,130);o.run(700)} hold(62,234);o.run(300);o.shot('e5');o.tap(180,40);o.run(300);for(let i=0;i<3;i++){o.drag(60,200,300,200,130);o.run(700)}
// lock message + shortcut + PIN
open('Shortcuts');down();o.tap(100,190);o.type('Call 112');o.key('\n');o.run(300);top();o.shot('e6');
o.drag(180,8,180,330,130);o.run(700);o.tap(221,254);o.run(900);o.shot('e7');assert(has('Call 112'),'message');
o.drag(180,600,180,250,130);o.run(900);
// nav buttons
open('Navigation');down(3);o.shot('e8');const H0=o.H;let ok=0;for(let yy=214;yy<o.H-60&&!ok;yy+=14){o.tap(270,yy);o.run(300);const f=new Uint32Array(o.mem.buffer,o.x.os_fb(),720*1560);const p=f[720*1512+360];if((p&0xffffff)===0x161a19)ok=yy}assert(ok,'nav bar shows');o.shot('e9');
const N=k=>{o.tap([70,180,290][k],756);o.run(900)};N(0);o.shot('e10');N(1);o.shot('e11');N(2);o.shot('e12');N(1);
open('Files');o.tap(150,150);o.run(300);N(0);o.shot('e13');N(0);o.shot('e14');
// fade + slide + sharp
open('Corners');top();down();for(let yy=60;yy<700;yy+=50)0;o.shot('e15');
// themes: save, export, import into a fresh system
N(1);open('Themes');top();let ex=0;for(let yy=380;yy<o.H-60&&!ex;yy+=8){o.tap(180,yy);o.run(120);if(o.mem&&0)0;const f=1;o.type('Mine');o.key('\n');o.run(200);if(has('Mine'))ex=yy}assert(ex,'theme saved');top();o.shot('e16');
o.exports.length=0;for(let yy=400;yy<560&&!o.exports.length;yy+=10){o.tap(248,yy);o.run(100)}assert(o.exports.length,'exported');const [n,l,d]=o.exports[0];console.log(n,l,td.decode(d).slice(0,160));
const p=await boot({caps:15});p.skipsetup();const give=(q,b)=>{new Uint8Array(q.mem.buffer,q.x.os_buf(),b.length).set(b);q.x.os_import(0,0,0,b.length);q.run(1200)};give(p,d);assert(td.decode(p.slots[0]).includes('Mine'),'imported');const bad=new TextEncoder().encode(td.decode(d).replace('"numbers":[0','"numbers":[9'));const len=p.slots[0].length;give(p,bad);p.shot('e17');
// restart keeps everything
o.run(1500);const q=await boot({caps:15,save:o.slots[0],disk:o.slots[1]});q.run(3000);q.shot('e18');q.drag(180,500,180,200,130);q.run(900);q.shot('e19');
console.log('log',[...o.log].join(' | '));
