// Drives the OS from the command line and saves screenshots.
import fs from 'fs'; import {execFileSync} from 'child_process';
export async function boot({w=720,h=1560,save=null,disk=null,t0=Date.UTC(2026,11,30,17,11)/1000,caps=1|2|4|8,light=()=>{},wasm='../build/dotti.wasm'}={}){
  let mem; const o={xs:[],sounds:[],slots:[save,disk],log:new Set(),power:[],vib:0,exports:[],rec:0};
  const str=p=>{const u=new Uint8Array(mem.buffer);let e=p;while(u[e])e++;return new TextDecoder().decode(u.slice(p,e))};
  const imp={env:{hal_sound:(k,f,m)=>o.sounds.push([k,Math.round(f),m]),hal_save:(s,p,n)=>{o.slots[s]=new Uint8Array(mem.buffer.slice(p,p+n))},hal_load:(s,p,max)=>{const d=o.slots[s];if(!d||d.length>max)return 0;new Uint8Array(mem.buffer).set(d,p);return d.length},
    hal_us:()=>Math.floor(performance.now()*1000)>>>0,hal_power:k=>{o.power.push(k);return 0},hal_vib:()=>{o.vib++},hal_caps:()=>caps,hal_rec:v=>{o.rec=v},hal_play:(p,n)=>{o.play=n},hal_export:(n,p,l)=>{o.exports.push([str(n),l,new Uint8Array(mem.buffer.slice(p,p+l))])},hal_import:k=>{o.imp=k},hal_light:v=>light(v),hal_torch:v=>{o.torch=v},hal_fs:()=>0,hal_x:(op,a,b,p,n)=>{const s=p?new TextDecoder().decode(new Uint8Array(mem.buffer,p,n).slice()):'';o.xs.push([op,a,b,s]);if(o.onx)o.onx(op,a,b,s)},hal_log:p=>o.log.add(str(p))}};
  const {instance}=await WebAssembly.instantiate(fs.readFileSync(new URL(wasm,import.meta.url)),imp); const x=instance.exports; mem=x.memory; o.mem=mem;
  x.os_init(w,h,777); let t=0,fr=0; o.frames=()=>fr; const s=w/360; o.H=h/s; o.max=0; o.x=x; o.now=()=>t;
  o.run=(ms)=>{const e=t+ms;while(t<e){t+=16;const a=performance.now();fr+=x.os_frame(t,t0+(t/1000|0));o.max=Math.max(o.max,performance.now()-a)}};
  o.tap=(a,b)=>{x.os_touch(0,a*s,b*s);o.run(48);x.os_touch(2,a*s,b*s);o.run(32)};
  o.down=(a,b)=>{x.os_touch(0,a*s,b*s);o.run(16)}; o.move=(a,b)=>{x.os_touch(1,a*s,b*s);o.run(16)}; o.up=(a,b)=>{x.os_touch(2,a*s,b*s);o.run(16)};
  o.drag=(a,b,c,d,ms=160,up=true)=>{o.down(a,b);const n=Math.max(2,ms/16|0);for(let i=1;i<=n;i++)o.move(a+(c-a)*i/n,b+(d-b)*i/n);if(up)o.up(c,d)};
  o.key=c=>{x.os_key(typeof c==='string'?c.codePointAt(0):c);o.run(16)}; o.type=s=>{for(const c of s)o.key(c)};
  o.shot=n=>{const b=Buffer.from(mem.buffer,x.os_fb(),w*h*4);fs.writeFileSync('/tmp/f.raw',b);execFileSync('python3',['-c',`from PIL import Image;Image.frombytes('RGB',(${w},${h}),open('/tmp/f.raw','rb').read(),'raw','BGRX').save('shots/${n}.png')`])};
  o.home=()=>{o.drag(180,o.H-8,180,o.H-260,130);o.run(900)}; o.unlock=()=>{o.run(3000);o.drag(180,600,180,250,130);o.run(900)};
  o.recents=()=>{o.drag(180,o.H-8,180,o.H-260,200,false);o.run(420);o.up(180,o.H-260);o.run(900)};
  o.lock=o.unlock; o.icon=(c,r,cols=4)=>[16+328/cols*(c+.5),r?o.H-115:o.H-219];
  o.next=()=>{o.tap(180,o.H-52);o.run(700)};
  o.skipsetup=()=>{o.run(3200);o.tap(180,o.H-128);o.run(900);for(let i=0;i<4;i++)o.next();o.tap(180,o.H-252-38);o.run(900);o.tap(180,o.H-44);o.run(900);o.tap(180,o.H-33);o.run(900);o.tap(180,o.H-74);o.run(900)};
  return o;
}
