import {boot} from './sim.mjs'; import assert from 'assert';
const L=+(process.argv[2]||0),T=L?'l'+L:'a'; const o=await boot({caps:15}); o.run(3200);o.tap(180,o.H-128);o.run(900);o.tap(180,206+94*L);for(let i=0;i<4;i++)o.next();o.tap(180,o.H-290);o.run(900);o.tap(180,o.H-44);o.run(900);o.tap(180,o.H-33);o.run(900);o.tap(180,o.H-74);o.run(900);
const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.key('\n');o.run(900)};
for(let i=0;i<2;i++){o.drag(300,200,60,200,130);o.run(700)} o.down(300,200);for(let i=1;i<9;i++)o.move(300-i*16,200);o.shot(T+1);for(let i=9;i<16;i++)o.move(300-i*16,200);o.up(60,200);o.run(900);o.shot(T+2);
o.tap(95,392);o.run(80);o.shot(T+3);o.run(900);o.home();o.run(300);
for(let i=0;i<3;i++){o.drag(300,200,60,200,130);o.run(700)} o.tap(40,320);o.run(600);o.shot(T+4);o.tap(30,700);o.run(300);o.home();
open(['To-do','Teen','Aufg'][L]);o.tap(300,o.H-86);o.run(500);o.type('Videó');o.key('\n');o.run(300);o.tap(180,344);o.run(300);o.tap(314,242);o.run(200);o.shot(T+5);o.tap(263,496);o.run(300);o.home();
open(['Contacts','Névj','Kont'][L]);o.tap(300,o.H-86);o.run(500);o.type('Ági');o.tap(180,272);o.type('+36 30 123 4567');o.key('\n');o.run(500);o.tap(263,456);o.run(500);o.tap(280,300);o.run(100);o.shot(T+6);o.home();
open(['Paint','Rajz','Mal'][L]);o.tap(32+296,o.H-124);o.run(500);o.shot(T+7);o.tap(263,o.H-404+358);o.run(400);o.drag(60,o.H-70,150,o.H-70,150);o.run(100);o.drag(60,200,300,420,200);o.shot(T+8);o.home();
open(['Terminal','Termin','Termin'][L]);o.shot(T+9);o.home();open(['Task M','Felad','Task'][L]);o.run(1100);o.shot(T+10);o.home();open(['Text Ed','Szöv','Textd'][L]);o.tap(150,150);o.run(400);o.tap(184,62);o.type('files');o.run(200);o.shot(T+11);o.tap(316,120);o.run(300);o.home();
open(['Storage','Tárhely','Speicher'][L]);o.shot(T+12);
o.drag(180,600,180,200,150);o.run(900);o.shot(T+13);
const before=o.slots[0]&&o.slots[0].slice();
// find the two rows by trying taps
let ex=0;for(let y=390;y<o.H-60&&!ex;y+=20){o.exports.length=0;o.imp=-1;o.tap(100,y);o.run(60);if(o.exports.length)ex=y} assert(ex,'no backup row');
const [nm,len,data]=o.exports[0];console.log(nm,len);for(let y=ex+50;y<ex+130&&o.imp!==2;y+=10){o.tap(100,y);o.run(60)}assert(o.imp===2,'no restore');
const give=d=>{new Uint8Array(o.mem.buffer,o.x.os_big(),d.length).set(d);o.x.os_import(3,0,0,d.length);o.run(1500)};
const bad=data.slice();bad[5000]^=3;give(bad);o.shot(T+14);give(data);o.shot(T+15);
o.run(2500);
console.log(L,'max',o.max.toFixed(1),[...o.log].join(' | '));
if(!L){const p=await boot({caps:15});p.skipsetup();const q=new Uint8Array(p.mem.buffer,p.x.os_big(),data.length);q.set(data);p.x.os_import(3,0,0,data.length);p.run(1500);p.drag(180,300,180,520,130);p.run(700);p.type('agi');p.run(300);p.shot(T+16);}
