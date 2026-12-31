import {boot} from './sim.mjs'; import assert from 'assert';
const L=+(process.argv[2]||0),T=L?'m'+L+'_':'m'; const o=await boot({caps:15|(L==2?288:0)}); o.run(3200);o.tap(180,o.H-128);o.run(900);o.tap(180,206+94*L);for(let i=0;i<4;i++)o.next();o.tap(180,o.H-290);o.run(900);o.tap(180,o.H-44);o.run(900);o.tap(180,o.H-33);o.run(900);o.tap(180,o.H-74);o.run(900);
const open=s=>{o.drag(180,300,180,520,130);o.run(700);o.type(s);o.run(200);o.key('\n');o.run(900)};
for(let i=0;i<2;i++){o.drag(300,200,60,200,130);o.run(700)} o.shot(T+1);o.drag(300,200,60,200,130);o.run(900);o.shot(T+2);o.home();o.run(300);
open(['Converter','Átvál','Umrech'][L]);for(const [x,y] of [[58,370],[140,370]])o.tap(x,y);o.shot(T+3);o.tap(290,290);o.run(200);o.shot(T+4);o.tap(90,360);o.tap(220,117);o.run(200);o.shot(T+5);o.home();
open(['Habits','Szok','Gewohn'][L]);o.tap(300,o.H-86);o.run(500);o.type('Videót vágni');o.key('\n');o.run(300);for(const [c,r] of [[12,1],[12,0],[11,6],[11,5],[11,3],[10,2],[9,4]])o.tap(44+c*22.7,208+r*22.4);o.shot(T+6);o.tap(263,444);o.run(300);o.tap(304,163);o.run(200);o.shot(T+7);o.home();
open(['Tumble','Toron','Stapel'][L]);o.shot(T+8);o.tap(180,300);o.run(400);for(let i=0;i<26;i++){const x=180+((i*7)%9-4)*36;o.drag(180,400,x,400,60);if(i%3==0)o.tap(180,300);o.down(180,300);o.move(180,340);o.move(181,420);o.up(182,470);o.run(150)}o.shot(T+9);o.home();
open(['Pairs','Mem','Memory'][L]);{const s=new Set();for(let r=0;r<60;r++){const i=r%20;o.tap(60+(i&3)*80,116+(i>>2)*100+50);o.run(i%2?900:250);if(r==5)o.shot(T+10)}}o.shot(T+11);o.home();
open(['Help','Súgó','Hilfe'][L]);o.shot(T+12);o.tap(180,155);o.run(300);o.tap(180,175);o.run(200);for(let i=0;i<5;i++)o.tap(180,400);o.run(300);o.tap(180,300);o.run(300);o.shot(T+13);
o.down(5,20);for(let r=0;r<10;r++)for(let c=0;c<7;c++)o.move((c+.5)*360/7,(r+.5)*o.H/10);o.up(300,o.H-30);o.run(300);o.shot(T+14);o.tap(30,62);o.run(300);
o.tap(180,225);o.run(300);o.tap(180,168);o.run(200);o.shot(T+15);o.tap(30,62);o.run(300);o.tap(180,295);o.run(300);o.tap(180,228);o.run(200);o.shot(T+16);o.tap(30,62);o.run(300);o.tap(180,365);o.run(300);o.shot(T+17);
if(L==2){o.drag(180,8,180,330,130);o.run(700);o.tap(57,254);assert(o.torch===1);o.run(200);o.shot(T+18)}
console.log(L,'max',o.max.toFixed(1),[...o.log].join(' | '));
