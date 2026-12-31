// 0.4: only the nine system apps say Dotti; switch, own names, Find by old name, 0.3 data kept, empty buttons
import {boot} from './sim.mjs'; import assert from 'assert';
const td=new TextDecoder(), C=4|8|512|1024|32768|65536|131072;
const o=await boot({caps:C}); o.skipsetup();
const top=()=>{for(let i=0;i<6;i++){o.drag(180,200,180,700,90);o.run(400)}},down=(n=1)=>{for(let i=0;i<n;i++){o.drag(180,640,180,300,130);o.run(700)}};
const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.shot('n_find_'+s);o.key('\n');o.run(900)};
o.shot('n_home'); open('dottisnake'); o.shot('n_snake'); o.home();
open('dottipics'); o.shot('n_pics'); o.home(); open('files'); o.shot('n_files'); o.home(); open('music'); o.shot('n_music'); o.home(); open('video'); o.shot('n_video'); o.home();
open('dottisearch'); o.shot('n_search'); o.home(); open('dottimaps'); o.shot('n_maps'); o.home();
for(let i=0;i<4;i++){o.drag(300,200,60,200,130);o.run(700);o.shot('n_page'+i)}
console.log('ok',[...o.log].join(' | '));
