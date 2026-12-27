// SPDX-License-Identifier: GPL-3.0-or-later
// Mono phase modulation. Each voice owns its feedback and phase history.
function fm4Voice(rate, note) {
  const tau = 2*Math.PI, sin = Math.sin;
  const base = 440 * 2**((note-69)/12);
  let a=0,b=0,c=0,d=0,last=0,env=1,amp=0,slow=null;
  return function render(out,p,gate=true) {
    const step = tau*base*2**(p.tune/12)/rate;
    const decay = Math.exp(-1/(rate*p.decay));
    const attack = 1-Math.exp(-1/(rate*.004));
    const release = Math.exp(-1/(rate*.045));
    const glide = 1-Math.exp(-1/(rate*.009));
    slow ??= {...p};
    for(let i=0;i<out.length;i++) {
      slow.depth += glide*(p.depth-slow.depth);
      slow.fb += glide*(p.fb-slow.fb);
      slow.ratio += glide*(p.ratio-slow.ratio);
      slow.level += glide*(p.level-slow.level);
      const m = slow.depth*env;
      const op4 = sin(d+last*slow.fb);
      last = .5*(last+op4);
      let y;
      switch(p.algo) {
        case 0: y=sin(a+m*sin(b+m*sin(c+m*op4))); break;
        case 1: y=.5*(sin(a+m*sin(b))+sin(c+m*op4)); break;
        case 2: y=sin(a+m*(sin(b)+sin(c)+op4)/3); break;
        case 3: y=sin(a+m*.5*(sin(b+m*op4)+sin(c+m*op4))); break;
        default: throw Error('Unknown routing');
      }
      amp = gate ? amp+(1-amp)*attack : amp*release;
      out[i]=y*amp*slow.level*.44;
      env*=decay;
      a=(a+step)%tau; b=(b+step*slow.ratio)%tau;
      c=(c+step*2)%tau; d=(d+step*slow.ratio*2)%tau;
    }
  };
}
const patches = [
  {name:'Sub bass',algo:0,tune:0,ratio:1,depth:2.1,fb:.24,decay:.16,level:.72},
  {name:'Glass bell',algo:1,tune:0,ratio:3.51,depth:3.4,fb:.15,decay:1.6,level:.68},
  {name:'Tin drum',algo:2,tune:0,ratio:5.72,depth:6,fb:1.5,decay:.08,level:.63},
  {name:'Reed',algo:3,tune:0,ratio:1.5,depth:1.85,fb:.58,decay:.8,level:.64}
];
