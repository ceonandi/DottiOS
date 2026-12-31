// makes a backup in the browser version, to be restored in the Android app
import {boot} from './sim.mjs'; import fs from 'fs'; import assert from 'assert';
const o=await boot({caps:15});o.skipsetup();const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.key('\n');o.run(900)};
open('notes');o.tap(300,o.H-86);o.run(400);o.type('My shopping list');o.key('\n');o.type('eggs, milk');o.run(900);o.home();open('paint');o.drag(60,200,300,420,200);o.tap(310,67);o.run(900);o.home();
open('storage');for(let i=0;i<4;i++){o.drag(180,640,180,300,130);o.run(600)}o.shot('wb');for(let y=o.H-60;y>120&&!o.exports.length;y-=14){o.tap(180,y);o.run(200)}
assert(o.exports.length);fs.writeFileSync('/tmp/web-backup.json',o.exports[0][2]);console.log('backup',o.exports[0][0],o.exports[0][1]);
