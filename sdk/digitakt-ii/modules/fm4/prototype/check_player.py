"""Numerical source-level check of FM4's inner loop, not a SHARC emulator."""
from pathlib import Path
import math, struct
lines=(Path(__file__).resolve().parents[1]/'src/player.sharc').read_text().splitlines()
table=[float(x) for l in lines if l.startswith('.float ') for x in l[7:].split(',')]
assert len(table)==1152
def render(route):
    regs={'F3':0.,'F4':0.,'F5':5.58,'F6':8.37,'F7':340.,'F8':110.,'F9':0.,
          'F10':table[1088],'R11':1023,'R12':32,'R13':route}
    pc=lines.index('sample:'); out=[];cmp=0
    for _ in range(6000):
        line=lines[pc];pc+=1
        if line=='R0 = DM(save+23)':break
        if line.startswith('//') or line.endswith(':') or line=='NOP':continue
        if line.startswith('IF '):
            _,test,line=line.split(' ',2)
            if not {'EQ':cmp==0,'NE':cmp!=0,'GT':cmp>0,'GE':cmp>=0}[test]:continue
        if line.startswith('JUMP '):pc=lines.index(line[5:]+':');continue
        if line.startswith('COMP('):
            a,b=line[5:-1].split(',');cmp=regs[a]-regs[b];continue
        left,right=line.split(' = ')
        if left=='DM(I0,M1)':out.append(regs['F0']);continue
        if left=='DM(save+25)':regs[left]=regs['F0'];continue
        if right=='DM(M0,I1)':regs['F0']=table[regs['M0']];continue
        if right=='DM(save+25)':regs['F0']=regs[right];continue
        if right.startswith('0x'):regs['F'+left[1:]]=struct.unpack('>f',bytes.fromhex(right[2:]))[0];continue
        if right=='0':regs['F'+left[1:]]=0.
        words=right.split()
        if len(words)==1:v=int(right) if right.isnumeric() else regs[right]
        elif len(words)==2:v=round(regs[words[1]]) if words[0]=='FIX' else regs[words[1]]
        else:
            a,op,b=words;x=regs[a];y=int(b) if b.isnumeric() else regs[b]
            v={'+':lambda:x+y,'-':lambda:x-y,'*':lambda:x*y,'AND':lambda:x&y}[op]()
        regs[left]=v
        if left=='R12':cmp=v
    assert len(out)==32
    s=lambda x:table[round(x)%1024]
    last=0.
    for i,actual in enumerate(out):
        a,b,m=i*5.58,i*8.37,340*table[1088]**i
        d=s(2*b+110*last);last=(last+d)/2
        expected=[s(a+m*s(b+m*s(2*a+m*d))),.5*(s(a+m*s(b))+s(2*a+m*d)),s(a+m*(s(b)+s(2*a)+d)/3),s(a+m*.5*(s(b+m*d)+s(2*a+m*d)))][route]
        assert abs(actual-.125*expected)<1e-6,(route,i,actual,expected)
    return tuple(out)
assert len({render(k) for k in range(4)})==4
print('PASS: all four native source paths match independent equations for 32 samples each')
