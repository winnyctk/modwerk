// Local instruction subset harness. Scalar, no pipeline or interrupts. Stops at CRET.
import fs from 'node:fs'
import assert from 'node:assert/strict'
const p=fs.readFileSync(process.argv[2]), end=96+p.readUInt32BE(8)-24
assert.equal(p.toString('ascii',end,end+4),'DMC2')
assert.equal(p.readUInt32BE(end+4),10)
const bin=p.subarray(end-32768,end),base=0x200f1000
const mem=new Uint32Array(8192)
let max=0
const notes=new Uint32Array(32)
function reset(){notes.fill(0);for(let i=0;i<8192;i++)mem[i]=bin.readUInt32LE(4*i)}
function render(voice,params,gate,pitch=1,cents=0,ops=0,extra=0){
 const r=new Uint32Array(128), f=new Float32Array(r.buffer), out=new Float32Array(32), bits=new Uint32Array(out.buffer)
 const v=0x2412cc+voice*472, dst=0x8045b3c0+voice*128
 r[4]=v;r[8]=dst;r[14]=32-voice;r[12]=32
 const input=new Map([[v+0x6e*4,gate],[v+0x6a*4,(pitch%2)*2**30],[v+0x6b*4,Math.floor(pitch/2)],[0x200c2d34+4*(voice>>1),params]])
 let pc=0,cmp=0,n=0,writes=0
 function transfer(addr,u,write){
  if(write&&addr>=dst&&addr<dst+128){assert.equal(addr,dst+4*writes);bits[writes++]=r[u];return}
  const field=(addr-0x250738-440*(voice>>1))/4
  if(field>=37&&field<=39){assert(!write);f[u]=[(ops&4095)+(extra<<12),30720-((ops>>>16)&4095),cents+(((ops>>>12)&15)<<6)+((ops>>>28)<<10)][field-37]/30720;return}
  if(addr===0x200240a8+64*(voice>>1)){assert(!write);r[u]=(notes[voice]<<24)|6000;return}
  if(!write&&input.has(addr)){r[u]=input.get(addr);return}
  let offset=addr-base
  assert(offset>=8192&&offset<32768&&offset%4===0,'memory '+addr.toString(16))
  if(write){
    assert(offset<8192+152||(offset>=8448+voice*32&&offset<8472+voice*32))
    mem[offset/4]=r[u]
  }else r[u]=mem[offset/4]
 }
 while(++n<6000){
  let h=bin.readUInt16LE(pc),op=h>>8,b=bin.readUInt16LE(pc+2)*65536+bin.readUInt16LE(pc+4)
  const cond=h>>1&31, take=cond===31||cond===0&&cmp===0||cond===16&&cmp!==0||cond===17&&cmp>=0||cond===18&&cmp>0
  if(h>>12===7){
   const w=h*65536+(b>>>16);r[w>>>7&255]=r[(w>>>22&63)*4+(w>>>15&3)];pc+=4;continue
  }
  pc+=6
  if(h===0||op===20)continue
  if(op===15){r[h&255]=b;continue}
  if(op===16||op===17){transfer(b*4,h&255,op===17);continue}
  if(h>>13===2){
   const i=16+(h>>9&7),m=32+(h>>6&7),post=h&4096,u=b>>>23&255
   if(u===28)break
   transfer(r[i]+(post?0:r[m]*4),u,b>>>31)
   if(post)r[i]+=r[m]*4
   continue
  }
  if(op===6){if(take)pc=((b&0xffffff)-0xbf8800)*2;continue}
  assert.equal(op,1)
  if(!take)continue
  const d=b>>8&15,x=b>>4&15,y=b&15,a=r[x]|0,c=r[y]|0
  switch(b>>>12){
   case 1:r[d]=a+c;break
   case 2:r[d]=a-c;break
   case 10:cmp=a-c;continue
   case 0x8a:cmp=f[x]-f[y];continue
   case 0x2a:r[d]=a-1;break
   case 0x21:r[d]=a;break
   case 0x40:r[d]=a&c;break
   case 0x81:f[d]=f[x]+f[y];break
   case 0x82:f[d]=f[x]-f[y];break
   case 0xa1:f[d]=f[x];break
   case 0xe1:f[d]=Math.min(f[x],f[y]);break
   case 0xe2:f[d]=Math.max(f[x],f[y]);break
   case 0xca:f[d]=a;break
   case 0xc9:r[d]=Math.round(f[x]);break
   case 0x130:f[d]=f[x]*f[y];break
   case 0x200:r[d]=c<0?a>>>-c:a<<c;break
   default:throw Error(b.toString(16))
  }
  cmp=r[d]|0
 }
 max=Math.max(max,n);assert(n<6000);assert.equal(writes,32)
 assert(out.every(x=>Number.isFinite(x)&&Math.abs(x)<=.125))
 return [...out]
}
reset()
const results=new Set()
for(let alg=0;alg<4;alg++){
 const params=alg|(42<<2)|(55<<9)|(66<<16)|(77<<23)
 const first=render(0,params,1)
 results.add(first.join())
 for(let i=1;i<32;i++)assert.deepEqual(render(i,params,1),first)
 for(let i=0;i<32;i++){
   for(let j=0;j<20;j++)render(i,j%2?params:0x3fffffff,1,1+j*.2)
   notes[i]++;assert.deepEqual(render(i,params,1),first)
   assert(render(i,params,0).every(v=>v===0))
   assert.deepEqual(render(i,params,1),first);render(i,params,0)
 }
}
assert.equal(results.size,4)
for(const pitch of [.5,1,2]){
 reset()
 const samples=Array.from({length:1500},()=>render(0,0,1,pitch)).flat()
 const hz=samples.filter((x,i)=>x>0&&samples[i-1]<=0).length
 console.log('pitch',pitch,hz); assert(Math.abs(hz-261.625565*pitch)<1)
}
console.log('PASS 32 voices, retrigger with continuous gate and after idle, gate, bounded output, 4 paths. Max scalar instructions',max)

function probe(alg,knob,high,voice=8){
 reset(); notes[voice]=1
 const settings=[50,34,53,32]
 function packed(){let [c,e,f,g]=settings;return alg|(c<<2)|(e<<9)|(f<<16)|(g<<23)}
 for(let i=0;i<500;i++)render(voice,packed(),1)
 settings[knob]=high?110:0
 for(let i=0;i<300;i++)render(voice,packed(),1)
 return Array.from({length:48},()=>render(voice,packed(),1)).flat()
}
for(let alg=0;alg<4;alg++)for(let k=0;k<4;k++){
 let a=probe(alg,k,false), b=probe(alg,k,true)
 let rms=Math.sqrt(a.reduce((s,x,i)=>s+(x-b[i])**2,0)/a.length)
 console.log(alg,'CEFG'[k],rms.toFixed(5));assert(rms>.001)
}

for(let v=0;v<32;v++){
 const phases=[0,25,50].map(c=>{reset();render(v,3|(20<<9)|(60<<16),1,1,c);return new Float32Array(mem.buffer)[8448/4+v*8+1]})
 assert(Math.abs(phases[2]/phases[0]-2**(50/1200))<.00001)
 assert(phases[0]<phases[1]&&phases[1]<phases[2])
}
console.log("Detune passed")

for(let alg=0;alg<4;alg++){
 const run=ops=>{reset();return Array.from({length:24},()=>render(8,alg|(60<<2)|(36<<9)|(55<<16)|(85<<23),1,1,13,ops)).flat()}
 const baseline=run(0)
 for(let i=0;i<8;i++)assert.notDeepEqual(run(12<<(4*i)),baseline)
 assert(run(65535).every(x=>x===0))
}
console.log('PASS all eight operator controls in all four algorithms')

const paths=new Set()
for(let a=0;a<8;a++){
 const run=ops=>{reset();return Array.from({length:24},()=>render(8,Math.min(a,3)|(60<<2)|(36<<9)|(55<<16)|(85<<23),1,1,13,ops,Math.max(a-3,0))).flat()}
 const baseline=run(0)
 assert(baseline.some(x=>Math.abs(x)>.01))
 paths.add(baseline.join())
 for(let i=0;i<8;i++)assert.notDeepEqual(run(12<<(4*i)),baseline)
 assert(run(65535).every(x=>x===0))
}
assert.equal(paths.size,8)
console.log("PASS eight distinct audible paths and all operator controls")
