// SPDX-License-Identifier: GPL-3.0-or-later
import {readFileSync,writeFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const {fm4Voice,patches}=Function(readFileSync(new URL('voice.js',import.meta.url),'utf8')+';return {fm4Voice,patches}')();
const rate=48000, out=new Float32Array(rate*8);
const shapes=new Set();
for(const p of patches){
  for(const note of [24,57,96]){
    const voice=fm4Voice(rate,note), x=new Float32Array(rate);
    voice(x,p);
    assert(x.every(v=>Number.isFinite(v)&&Math.abs(v)<=.44));
    assert(x.some(v=>Math.abs(v)>.12));
    voice(x,p,false);
    assert(Math.abs(x.at(-1))<1e-8);
  }
  const test=new Float32Array(512);
  fm4Voice(rate,57)(test,{...patches[0],algo:p.algo});
  shapes.add(test.join(','));
  const v=fm4Voice(rate,[36,64,48,57][p.algo]),start=p.algo*2*rate;
  v(out.subarray(start,start+rate*1.5),p);
  v(out.subarray(start+rate*1.5,start+rate*2),p,false);
}
assert.equal(shapes.size,4);
const sine=new Float32Array(rate);
fm4Voice(rate,69)(sine,{...patches[0],depth:0});
assert.equal(sine.filter((v,i)=>v>0&&sine[i-1]<=0).length,440);
console.log('PASS: 4 distinct algorithms, 12 note tests, bounded output, release and A440');
if(process.argv[2]){
 const b=Buffer.alloc(44+2*out.length);
 b.write('RIFF');b.writeUInt32LE(b.length-8,4);b.write('WAVEfmt ',8);
 b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(1,22);
 b.writeUInt32LE(rate,24);b.writeUInt32LE(rate*2,28);b.writeUInt16LE(2,32);
 b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(b.length-44,40);
 out.forEach((v,i)=>b.writeInt16LE(Math.round(v*32767),44+2*i));
 writeFileSync(process.argv[2],b);
}
