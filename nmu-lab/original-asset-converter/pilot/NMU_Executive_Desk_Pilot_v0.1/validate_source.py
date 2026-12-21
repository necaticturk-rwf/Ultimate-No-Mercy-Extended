"""Validate source package. Requires Python 3 and Pillow; does not implement AKI conversion."""
import json, math, struct, hashlib, re
from pathlib import Path
from PIL import Image
P=Path(__file__).resolve().parent
m=json.loads((P/'asset_manifest.json').read_text())
results=[]
def check(value,label):
 if not value: raise AssertionError(label)
 results.append(label)
def parse_obj(f):
 verts=[];uv=[];faces=[];mtl=[];use=[]
 for ln in f.read_text().splitlines():
  t=ln.split()
  if not t:continue
  if t[0]=='v':verts.append(tuple(map(float,t[1:])))
  if t[0]=='vt':uv.append(tuple(map(float,t[1:])))
  if t[0]=='f':faces.append([tuple(int(i) for i in token.split('/')) for token in t[1:]])
  if t[0]=='mtllib':mtl.append(t[1])
  if t[0]=='usemtl':use.append(t[1])
 return verts,uv,faces,mtl,use
def cross(u,v):return (u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
for name,t in m['textures'].items():
 full=P/t['texture_path']; indexed=P/t['indexed_texture_path']
 with Image.open(full) as i, Image.open(indexed) as j:
  i.load();j.load()
  check(i.size==j.size==(64,64),f'{name}: 64x64 both files')
  # PNG IHDR: bit depth 4, color type 3 (indexed).
  check(indexed.read_bytes()[24:26]==bytes([4,3]),f'{name}: indexed PNG bit depth 4, color type 3')
  check(j.mode=='P' and len(j.getpalette())==48 and len(j.getcolors())<=16 and 'transparency' not in j.info,f'{name}: 16-entry opaque palette')
  check(i.mode=='RGB' and i.tobytes()==j.convert('RGB').tobytes(),f'{name}: RGB and indexed pixels exactly match')
  rgb5=t['palette_rgb5'];colors=[tuple((x<<3)|(x>>2) for x in c) for c in rgb5]
  check(j.getpalette()==[v for c in colors for v in c],f'{name}: palette RGB555 exact')
  check(t['palette_rgba5551_hex']==[f'{((r<<11)|(g<<6)|(b<<1)|1):04X}' for r,g,b in rgb5],f'{name}: RGBA5551 reference values exact')
allv=[];alluv=[];allfaces=[];off=0
for part in m['parts']:
 id=part['part_id']; f=P/part['model_path']
 v,uv,faces,mtl,use=parse_obj(f)
 check(len(v)==part['vertices']==len(uv) and len(faces)==part['triangles'],f'{id}: mesh counts and one UV per vertex')
 check(len(v)<=127 and len(faces)<=255,f'{id}: documented mesh limits')
 check(len(mtl)==1 and (f.parent/mtl[0]).resolve()==(P/part['material_path']).resolve() and use==[part['material']],f'{id}: one material')
 tx=[l.split(maxsplit=1)[1] for l in (P/part['material_path']).read_text().splitlines() if l.startswith('map_Kd ')]
 check(len(tx)==1 and ((P/part['material_path']).parent/tx[0]).resolve()==(P/part['texture_path']).resolve() and (P/part['texture_path']).is_file(),f'{id}: texture path resolves')
 check(all(len(face)==3 and all(1<=a<=len(v) and 1<=b<=len(uv) and a==b for a,b in face) for face in faces),f'{id}: triangulation and matching vertex/UV indices')
 bbox_min=[min(pt[i] for pt in v) for i in range(3)]; bbox_max=[max(pt[i] for pt in v) for i in range(3)]
 check(bbox_min==part['bbox_min'] and bbox_max==part['bbox_max'],f'{id}: bbox exact')
 center=[(a+b)/2 for a,b in zip(bbox_min,bbox_max)]
 for face in faces:
  a,b,c=[v[ref[0]-1] for ref in face]
  n=cross(sub(b,a),sub(c,a))
  fc=tuple((x+y+z)/3 for x,y,z in zip(a,b,c))
  assert dot(n,n)>0 and dot(n,sub(fc,center))>0, (id,'degenerate or inward-facing triangle')
 check(True,f'{id}: no degenerate triangles and outward winding')
 e=part['encoding_candidate'];sc=e['scale'];offset=e['offset_units_of_16']
 check(all(x/sc-16*offset[i]==round(x/sc-16*offset[i]) and -128<=x/sc-16*offset[i]<=127 for pt in v for i,x in enumerate(pt)),f'{id}: integer position encoding candidate, exact reconstruction with scale 6')
 check(all(0<=u<=1 and 0<=v_<=1 and abs(u*64-round(u*64))<1e-6 and abs((1-v_)*64-round((1-v_)*64))<1e-6 for u,v_ in uv),f'{id}: normalized UVs and exact integer texels (page 0)')
 allv+=v;alluv+=uv;allfaces+=[[(i+off,j+off) for i,j in face] for face in faces];off+=len(v)
v,uv,faces,mtl,use=parse_obj(P/'assembled/executive_desk.obj')
check(v==allv and uv==alluv and faces==allfaces,'assembled OBJ equals concatenated independent geometry and UVs')
check(len(v)==m['total_vertices'] and len(faces)==m['total_triangles'],'total counts correct')
check(len(use)==m['part_count'] and set(use)==set(m['textures']),'assembled material names match')
check([min(a[i] for a in v) for i in range(3)]==m['bounds']['min'] and [max(a[i] for a in v) for i in range(3)]==m['bounds']['max'],'assembled bounds correct')
check(all(abs(x)<=127 for a in v for x in [a[0]/6,a[1]/6,a[2]/6]),'full asset uses signed byte candidate with scale 6, zero offsets')
out='SOURCE ASSET VALIDATION — PASS\n'+'\n'.join('PASS '+s for s in results)+f'\n\n{len(results)} checks passed. No AKI encoder, engine, display-list, collision, or in-game checks performed.\n'
(P/'validation/source_validation.txt').write_text(out)
print(out)
