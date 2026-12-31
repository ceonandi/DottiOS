// 0.3 stage A: names, themes, colours, undo, editors. Finds rows by trying taps, so it works in every language.
import {boot} from './sim.mjs'; import {execFileSync} from 'child_process'; import assert from 'assert';
const L=+(process.argv[2]||0),T='c'+L+'_'; const o=await boot({caps:15}); o.run(3200);o.tap(180,o.H-128);o.run(900);o.tap(180,206+94*L);for(let i=0;i<4;i++)o.next();o.tap(180,o.H-290);o.run(900);o.tap(180,o.H-44);o.run(900);o.tap(180,o.H-33);o.run(900);o.tap(180,o.H-74);o.run(900);
const S=await import('fs'); const save=()=>{o.run(900);return o.slots[0]};
const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.key('\n');o.run(900)};
const scroll=(n=1)=>{for(let i=0;i<n;i++){o.drag(180,620,180,220,260);o.run(900)}};
const top=()=>{for(let i=0;i<6;i++){o.drag(180,200,180,700,90);o.run(500)}};
let k=0; const shot=()=>o.shot(T+(++k));
// main list: name card 120..210 then rows of 70
const page=i=>{top();const y=210+i*70+31;if(y<o.H-40)o.tap(180,y);else{scroll(3);o.tap(180,y-(210+12*70+40-34+24-(o.H-34)));}o.run(300)};
const set=()=>{open('DottiSettings');for(let i=0;i<2;i++){top();o.tap(34,62);o.run(200)}};
set();shot();
page(0);shot();scroll();shot();o.tap(270,120);o.run(500);shot();top();shot();o.tap(297,62);o.run(500);shot();o.tap(34,62);o.run(200);
page(1);scroll(3);shot();
o.home();set();page(3);shot();o.tap(290,285);o.run(300);shot();o.tap(180,372);o.run(300);shot();o.tap(150,330);o.run(200);o.type('My thing');shot();o.home();shot();
open('My thing');shot();o.home();
const Q=[['Separate','Sound set','Shortcuts','Quick set','Navig','Themes'],['Külön','Hangk','Parancs','Gyorsb','Navig','Témák'],['Getrennte','Klang','Kurzb','Schnelle','Navig','Themen']][L];
open(Q[0]);shot();o.tap(130,144+200+30);o.run(500);o.tap(250,o.H-300);o.run(200);o.tap(263,o.H-404+358);o.run(300);shot();o.tap(130,144+200+68*2+30);o.run(500);o.tap(60,o.H-200);o.run(100);shot();o.tap(263,o.H-404+358);o.run(300);o.tap(130,144+200+68*3+30);o.run(500);o.tap(200,o.H-300);o.tap(263,o.H-404+358);o.run(300);shot();o.home();shot();
open(Q[1]);shot();o.tap(100,390);o.run(200);assert(o.sounds.at(-1)[0]>=5);o.home();
open(Q[2]);scroll();shot();o.tap(100,200);shot();top();shot();o.home();
open(Q[3]);shot();o.tap(140,192);o.run(100);o.tap(140,560);o.run(200);shot();o.home();
open(Q[4]);top();shot();o.tap(100,144+102+26+76+26+58*3+20);o.run(200);shot();scroll();shot();scroll();shot();o.home();
open(Q[5]);top();o.tap(180,472);o.run(500);o.type('Mine');shot();o.key('\n');o.run(500);shot();o.tap(248,436);o.run(500);shot();console.log('exports',o.exports.length);o.home();o.run(500);shot();
console.log(L,'max',o.max.toFixed(1),[...o.log].join(' | ')); console.log('shots',k);
