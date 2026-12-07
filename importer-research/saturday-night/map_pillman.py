import pillman_decode as p
import hashlib, struct, collections, json, pathlib, re, functools

def norm_rom(b):
 if b[:4]==b'\x37\x80\x40\x12':
  c=bytearray(b);c[::2],c[1::2]=b[1::2],b[::2];return bytes(c)
 if b[:4]==b'\x40\x12\x37\x80':return b''.join(b[i:i+4][::-1] for i in range(0,len(b),4))
 assert b[:4]==b'\x80\x37\x12\x40';return b
class Files:
 def __init__(self,b,table,count,base):self.b=b;self.t=struct.unpack_from(f'>{count}I',b,table);self.base=base
 @functools.lru_cache(maxsize=8192)
 def get(self,i):
  if not 0<i<len(self.t):raise ValueError(i)
  a,z=self.base+(self.t[i-1]&~1),self.base+(self.t[i]&~1)
  if not 0<=a<=z<=len(self.b):raise ValueError((i,a,z))
  d=self.b[a:z]
  if not self.t[i-1]&1:return d
  n=int.from_bytes(d[:4],'big');assert 0<=n<0x400000
  ring=bytearray(4096);r=0xfee;pos=4;o=bytearray()
  while len(o)<n:
   f=d[pos];pos+=1
   for k in range(8):
    if len(o)>=n:break
    if f>>k&1:
     x=d[pos];pos+=1;ring[r]=x;r=(r+1)&4095;o.append(x)
    else:
     a,c=d[pos:pos+2];pos+=2;start=a|((c&0xf0)<<4);ln=(c&15)+3
     for u in range(ln):
      x=ring[(start+u)&4095];ring[r]=x;r=(r+1)&4095;o.append(x)
      if len(o)>=n:break
  return bytes(o)
def names(f,ids,rec):
 names=[]
 for i in ids:
  d=f.get(i);n=int.from_bytes(d[:2],'big')//2
  assert n*2<=len(d)
  for k in range(n):
   o=int.from_bytes(d[2*k:2*k+2],'big');names.append(d[o:d.index(0,o)].decode('latin1'))
 d=f.get(rec);return {i*10:names[k] for i in range(len(d)//20) if (k:=int.from_bytes(d[i*20:i*20+2],'big'))<len(names)}
def words(x):return struct.unpack(f'>{len(x)//2}h',x)
def run(source,nm,wm):
 report=p.init(source)
 nb=norm_rom(nm);wb=norm_rom(wm)
 assert hashlib.sha1(nb).hexdigest()=='91cee3d096f4a76644d8b35b9aead6448909abd1';assert hashlib.sha1(wb).hexdigest()=='442d417a52ed672ca1a47e7261a5414debb1e27a'
 N=Files(nb,0x16C31D8,19459,0x1BD150);W=Files(wb,0x11778BE,0xA120//4,0x144AA0);S=Files(p.b,p.FILE_TABLE,p.FILE_COUNT,p.FILE_BASE)
 cpu=p.CPU();slots,abilities=cpu.decode(986,985)
 sn=names(S,(0x95,0x96,0x97),0x94);nn=names(N,(0x6a,0x6b,0x6c,0x6d,0x6e),0x69)
 sm=words(S.get(0x3ae));nm=words(N.get(0x1f0));print('move tables',len(sm),len(nm),flush=True)
 # hash only necessary animations from Pillman's groups, then scan target library as upstream does
 h={}
 for i in range(0x2dd9,0x4474):
  v=hashlib.sha256(N.get(i)).digest();h.setdefault(v,i-0x3322)
 ix=collections.defaultdict(list)
 for i in range(0,len(nm)-9,10):ix[nm[i:i+10]].append(i)
 @functools.lru_cache(None)
 def anim(a):
  if a<=0:return a
  f=a+0x19db
  if not 0<f<len(S.t):return None
  return h.get(hashlib.sha256(S.get(f)).digest())
 @functools.lru_cache(None)
 def matches(m):
  base=m-m%10
  if base+10>len(sm):return []
  seq=tuple(anim(a) for a in sm[base:base+10]);return [i+m%10 for i in ix.get(seq,[]) if any(a is not None and a>0 for a in seq)] if None not in seq else []
 mapped=[]; stats=collections.Counter()
 for i,(m,f2,f3,f4) in enumerate(slots):
  if m in (0,65535):stats['empty_or_sentinel']+=1;continue
  cand=matches(m);name=sn.get(m-m%10,'');same=[k for k,v in nn.items() if name and v.casefold()==name.casefold()]
  status='unique_exact_animation_candidate' if len(cand)==1 else 'ambiguous_exact_animation_candidates' if cand else 'name_only_candidate' if same else 'unresolved'
  stats[status]+=1
  mapped.append({'source_slot':i,'source_move_id':m,'source_name':name,'animation_candidate_ids':cand,'animation_candidate_names':[nn.get(x-x%10,'') for x in cand],'name_only_candidate_ids':[x+m%10 for x in same] if not cand else [],'status':status})
 # Compare source animations referenced by Pillman against original WM2000, independent from No Mercy match.
 ref={a+0x19db for m,*_ in slots if m not in (0,65535) for a in sm[m-m%10:m-m%10+10] if a>0}; compare=collections.Counter(); changed=[]
 for f in sorted(ref):
  if f>=len(W.t) or f>=len(S.t):compare['out_of_range']+=1;continue
  same=S.get(f)==W.get(f);compare['same_as_retail' if same else 'different_from_retail']+=1
  if not same:changed.append(f)
 # Compare the exact source appearance bytes to the original WM2000 record at the same slot.
 def va(x):
  a=x-0x80000400+0x1000
  if not 0x1000<=a<0x144aa0:raise ValueError('Retail pointer out of main segment')
  return a
 def w32(x):return struct.unpack_from('>I',wb,va(x))[0]
 rec=w32(0x800411b0+31*4); no=va(w32(rec)); retail_name=wb[no:wb.index(0,no)].decode('latin1')
 original_looks=[wb[va(w32(rec+0x14+4*k)):va(w32(rec+0x14+4*k))+36] for k in range(4)]
 pilot=report['records'][31]; actual_looks=[source[int(x,16):int(x,16)+36] for x in pilot['look_rom_offsets']]
 look_diff=[sum(a!=b for a,b in zip(x,y)) for x,y in zip(actual_looks,original_looks)]
 print('stats',stats,'animation compare',compare,flush=True)
 print('special slots',[(x['source_slot'],x['source_name'],x['status'],x['animation_candidate_names']) for x in mapped if x['source_slot'] in (70,72,81,83,102,123,153,180,181,185,246,247,248,249,250,251,252,253,254,255,256,257,258,259,260,261,262,263,264,265,266,267,268,269,270,271,272,273,274,275,276,277,278,279,280,281,282,283,284,285,286,287,288,289,290,291)])
 return {'source':'WCW Saturday Night Remastered USA v1.0','pilot':'Brian Pillman','decoded_slots':len(slots),'decoded_ability_fields':len(abilities),'source_cpu_instruction_count':cpu.steps,'stats':dict(stats),'source_animation_file_comparison':dict(compare),'changed_primary_animation_file_ids':changed,'retail_same_slot_name':retail_name,'costume_byte_differences_vs_retail_same_slot':look_diff,'source_id':pilot['source_id'],'source_record_slot':pilot['slot'],'moves':mapped,'limitations':['Exact animation candidate is not proof of target slot legality, damage or move semantics. No moves.json generated.','Name-only matches are not accepted mappings.','Only primary file table tested; runtime overrides not validated.','No model, portraits, target packing or game test.']}
if __name__=='__main__':
 import argparse
 q=argparse.ArgumentParser();q.add_argument('source',type=pathlib.Path);q.add_argument('nomercy',type=pathlib.Path);q.add_argument('wm2000',type=pathlib.Path);q.add_argument('--out',type=pathlib.Path,required=True);a=q.parse_args();j=run(a.source.read_bytes(),a.nomercy.read_bytes(),a.wm2000.read_bytes());a.out.write_text(json.dumps(j,indent=2,ensure_ascii=False)+'\n')
