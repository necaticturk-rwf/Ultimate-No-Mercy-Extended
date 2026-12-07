"""Bounded integer MIPS interpreter for the source game's moveset unpack routine.
Developer-side diagnostic only, not a game emulator or game runtime.
Only execute the validated WCW Saturday Night Remastered v1.0 ROM.
"""
import struct
from probe import probe,SEGMENTS,FILE_TABLE,FILE_COUNT,FILE_BASE
b = None
t = None
def init(rom):
 global b,t
 report=probe(rom)
 b=rom
 t=struct.unpack_from(f'>{FILE_COUNT}I',b,FILE_TABLE)
 return report
def file(i):
 a,z=FILE_BASE+(t[i-1]&~1),FILE_BASE+(t[i]&~1); d=b[a:z]
 if not t[i-1]&1:return d
 n=int.from_bytes(d[:4],'big'); assert n<0x400000
 ring=bytearray(4096); r=0xfee; p=4; o=bytearray()
 while len(o)<n:
  f=d[p];p+=1
  for k in range(8):
   if len(o)>=n:break
   if f>>k&1: x=d[p];p+=1; seq=[x]
   else:
    a,c=d[p:p+2];p+=2; pos=a|((c&0xf0)<<4); ln=(c&15)+3
    for u in range(ln):
     x=ring[(pos+u)&4095];ring[r]=x;r=(r+1)&4095;o.append(x)
     if len(o)>=n:break
    continue
   for x in seq:ring[r]=x;r=(r+1)&4095;o.append(x)
 return bytes(o)
MASK=0xffffffff
def sx(x,n):return x-(1<<n) if x>>(n-1)&1 else x
class CPU:
 def __init__(self):
  self.m=bytearray(0x800000)
  for va,ro,size in SEGMENTS:self.m[va&0x7fffff:(va&0x7fffff)+size]=b[ro:ro+size]
  self.r=[0]*32;self.hi=self.lo=0;self.steps=0
 def idx(self,a,n):
  a &=MASK
  if not 0x80000000<=a<=0x807fffff or a+n>0x80800000:raise ValueError(f'bad ram {a:x} pc={self.pc:x}')
  return a&0x7fffff
 def load(self,a,n):i=self.idx(a,n);return int.from_bytes(self.m[i:i+n],'big')
 def store(self,a,n,x):i=self.idx(a,n);self.m[i:i+n]=(x&((1<<(n*8))-1)).to_bytes(n,'big')
 def call(self,pc,args):
  r=self.r;r[4:8]=args;r[29]=0x807ff000;r[31]=0x807ff800;nextpc=pc+4
  while pc!=0x807ff800:
   self.pc=pc;self.steps+=1
   if self.steps>2000000:raise ValueError('timeout')
   w=self.load(pc,4); op=w>>26; s=(w>>21)&31;t=(w>>16)&31;d=(w>>11)&31;sa=(w>>6)&31;f=w&63;imm=w&65535;si=sx(imm,16);a=r[s];v=r[t];jump=None; skip=False; val=None;dst=t
   if op==0:
    dst=d
    if f==0:val=v<<sa
    elif f==2:val=v>>sa
    elif f==3:val=sx(v,32)>>sa
    elif f==4:val=v<<(a&31)
    elif f==6:val=v>>(a&31)
    elif f==7:val=sx(v,32)>>(a&31)
    elif f==8:jump=a
    elif f==9:jump=a;val=pc+8
    elif f==16:val=self.hi
    elif f==17:self.hi=a
    elif f==18:val=self.lo
    elif f==19:self.lo=a
    elif f in (24,25):z=(sx(a,32)*sx(v,32) if f==24 else a*v);self.lo=z&MASK;self.hi=(z>>32)&MASK
    elif f in (32,33):val=a+v
    elif f in (34,35):val=a-v
    elif f==36:val=a&v
    elif f==37:val=a|v
    elif f==38:val=a^v
    elif f==39:val=~(a|v)
    elif f==42:val=int(sx(a,32)<sx(v,32))
    elif f==43:val=int(a<v)
    else:raise ValueError(f'special {f} pc={pc:x} w={w:x}')
   elif op in (2,3):
    jump=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
    if op==3:r[31]=pc+8
   elif op in (4,5,6,7,20,21,22,23,1):
    if op==1:
     cond=sx(a,32)<0 if t in (0,2,16,18) else sx(a,32)>=0
     if t in (16,17,18,19):r[31]=pc+8
     likely=t in (2,3,18,19)
    else:
     cond={4:a==v,5:a!=v,6:sx(a,32)<=0,7:sx(a,32)>0}[op if op<20 else op-16];likely=op>=20
    if cond:jump=pc+4+si*4
    elif likely:skip=True
   elif op in (8,9):val=a+si
   elif op==10:val=int(sx(a,32)<si)
   elif op==11:val=int(a<(si&MASK))
   elif op==12:val=a&imm
   elif op==13:val=a|imm
   elif op==14:val=a^imm
   elif op==15:val=imm<<16
   elif op in (32,33,35,36,37,39):
    n={32:1,33:2,35:4,36:1,37:2,39:4}[op];val=self.load(a+si,n)
    if op in (32,33,35):val=sx(val,n*8)
   elif op in (40,41,43):self.store(a+si,{40:1,41:2,43:4}[op],v)
   else:raise ValueError(f'op {op} pc={pc:x} w={w:x}')
   if val is not None and dst:r[dst]=val&MASK
   r[0]=0
   if skip:pc=nextpc+4;nextpc=pc+4
   else:pc=nextpc;nextpc=jump if jump is not None else nextpc+4
 def decode(self,mv,ab):
  for addr,data in ((0x80780000,file(mv)),(0x80780100,file(ab))):i=self.idx(addr,len(data));self.m[i:i+len(data)]=data
  self.call(0x80004d0c,[0x80780000,0x80781000,0x80780100,0x80782000]);s=[(self.load(0x80781000+6*i,2),*[self.load(0x80781000+6*i+k,1) for k in (2,3,4)]) for i in range(292)];a=[sx(self.load(0x80782000+2*i,2),16) for i in range(50)];return s,a
