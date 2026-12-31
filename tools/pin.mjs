import {boot} from './sim.mjs'; import assert from 'assert';
const o=await boot({caps:47}); o.skipsetup();
o.drag(180,300,180,520,130);o.run(700);o.type('PIN');o.key('\n');o.run(900);o.tap(100,712);o.run(600);
for(const c of '1234'){o.key(c)}o.run(400);for(const c of '1234'){o.key(c)}o.run(500);o.home();o.x.os_button(1);o.run(400);o.shot('p1');o.x.os_button(1);o.run(300);
o.drag(180,600,180,250,130);o.run(700);o.shot('p2');for(let k=0;k<3;k++){for(const c of '1111')o.key(c);o.run(900)}o.shot('p3');o.tap(180,Math.min(o.H-34,Math.max(74,(o.H-530)/2+44)+58+34+312+24)-4);o.run(700);o.shot('p4');
o.type('eras');o.run(100);o.tap(263,292);o.run(300);const s=o.slots[0].slice();o.type('e');o.run(100);o.shot('p5');o.tap(263,292);o.run(3000);o.shot('p6');
// sleep: dim then off on a device with a backlight
const l=[];const p=await boot({caps:47,light:v=>l.push(v)});p.skipsetup();p.run(70000);p.shot('p7');console.log('light',l.join(','));p.x.os_button(1);p.run(400);p.shot('p8');console.log('light',l.join(','));
const n=p.frames();p.run(4000);console.log('frames drawn while waking lock screen 4 s:',p.frames()-n);
