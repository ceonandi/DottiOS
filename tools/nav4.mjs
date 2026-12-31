import {boot} from './sim.mjs';
const o=await boot({caps:15});o.skipsetup();const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.key('\n');o.run(900)};
open('Navigation');for(let i=0;i<4;i++){o.shot('v'+i);o.drag(180,640,180,300,130);o.run(700)}
