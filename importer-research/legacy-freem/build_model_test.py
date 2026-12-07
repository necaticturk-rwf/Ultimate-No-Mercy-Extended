"""Experimental Freem capture -> Ultimate No Mercy low-detail model pack.
Not a full moveset converter. Input is the Alpha 0.3 P1_Misawa capture folder.
"""
import argparse, hashlib, json, struct
from pathlib import Path
from collections import Counter
from PIL import Image, ImageDraw

# Documented VPW2 layer ordering, with experimental wrist/pad placement.
LAYERS={1:[0xc8],6:[0xd4,0x204,0x214],7:[0xd8],8:[0x218],
        11:[0x1d8,0x200],12:[0x1fc],13:[0xf0,0x20c,0x21c],14:[0xf4],15:[0x220],
        16:[0x1d8,0x208],19:[0x1fc],5:[0x224],4:[0x228],20:[0x22c,0x230]}
HAIR={0x224,0x228,0x22c,0x230}
# Known No Mercy hand model slots are left to engine, as in WM2K imports.
HAND={9:0x1112,10:0x1113,17:0x1119,18:0x111a}

def colors(b):return list(struct.unpack('>'+str(len(b)//2)+'H',b))
def read_texture(t,p):
    w,h=t[0]+1,t[1]+1; n=w*h; data=t[8:]; pal=colors(p)
    if len(data)==n: idx=list(data)
    elif len(data)==n//2: idx=[i for x in data for i in (x>>4,x&15)]
    else: raise ValueError(f'Bad texture dimensions {w}x{h}, {len(data)}')
    if max(idx)>=len(pal):raise ValueError('Palette index out of range')
    return w,h,[pal[i] for i in idx]
def rgba(c):return ((c>>11&31)*255//31,(c>>6&31)*255//31,(c>>1&31)*255//31,255 if c&1 else 0)
def overlay(base,layer,w,h,lw,lh):
    # Both files share the model UV space. Resize only when the layer resolution differs.
    # Palette alpha bit is the working assumption; original engine's tint flags are not reproduced.
    for y in range(h):
        for x in range(w):
            c=layer[(y*lh//h)*lw+x*lw//w]
            if c&1:base[y*w+x]=c

def encode(t,pix,w,h):
    # Preserve the original CI4 footprint for 128x32; CI8 up to 2048 pixels.
    limit=16 if w*h>2048 else 256
    count=Counter(pix); pal=list(count)
    if len(pal)>limit:
        im=Image.new('RGB',(w,h));im.putdata([rgba(c)[:3] for c in pix]);q=im.quantize(colors=limit,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
        raw=q.getpalette();pal=[((raw[i*3]>>3)<<11)|((raw[i*3+1]>>3)<<6)|((raw[i*3+2]>>3)<<1)|1 for i in range(limit)]; idx=list(q.getdata())
    else:
        table={c:i for i,c in enumerate(pal)};idx=[table[c] for c in pix]
    head=bytearray(t[:8]); head[2:4]=struct.pack('>H',limit)
    # CI4 format records in known working packages use 0x20 as palette count (bytes).
    if limit==16:head[2:4]=b'\x00\x20'; payload=bytes((idx[i]<<4)|idx[i+1] for i in range(0,len(idx),2))
    else:payload=bytes(idx)
    pal=(pal+[1]*256)[:256]
    return bytes(head)+payload,struct.pack('>256H',*pal)

def build(src,out):
    src=Path(src);out=Path(out);out.mkdir(parents=True,exist_ok=False);model=out/'model';files=model/'files';files.mkdir(parents=True)
    manifest=json.loads((src/'manifest.json').read_text());desc=(src/'descriptor_vpw2.bin').read_bytes();assert len(desc)==624
    def f(i):return (src/'rom_files'/f'{i:04X}.bin').read_bytes()
    paths=[];field=[];lookup={}; report=[]; thumbs=[]
    def add(off,d):
        name='files/'+hashlib.sha1(d).hexdigest()[:16]+'.bin'
        if name not in lookup:lookup[name]=len(paths);paths.append(name);(model/name).write_bytes(d)
        field.append([off,lookup[name]])
    # Descriptor has the layout of the existing WM2K packs, not VPW2's overlay tail.
    target=bytearray(624)
    for slot,id in HAND.items():struct.pack_into('>H',target,slot*8,id)
    target[0x262:0x266]=b'\x01\x00\x40\x00';target[0x268:0x26c]=b'WM2K'
    for r in manifest['base_entries']:
        if not r['model']:continue
        off=r['offset'];slot=off//8;g=f(r['model']);t=f(r['texture']);p=f(r['palette']);v=g[1]&127;faces=g[2]&127;end=8+v*8+faces*3
        if not end<=len(g)<=end+3:raise ValueError(f'Bad geometry {r["part"]}: {end} vs {len(g)}')
        if max(g[8+v*8:end],default=0)>=v:raise ValueError('Invalid face vertex')
        w,h,pix=read_texture(t,p);applied=[]
        for o in LAYERS.get(slot,[]):
            a,b=struct.unpack_from('>HH',desc,o)
            if not a:continue
            lt,lp=(f(a),f(b)) if o in HAIR else (f(a+1),f(a))
            lw,lh,lpx=read_texture(lt,lp);overlay(pix,lpx,w,h,lw,lh);applied.append(hex(o))
        tex,pal=encode(t,pix,w,h)
        if slot not in HAND:add(off,g)
        add(off+2,tex);add(off+4,pal)
        # Verify encoded texture roundtrips its dimensions and index table.
        assert read_texture(tex,pal)[:2]==(w,h)
        im=Image.new('RGBA',(w,h));im.putdata([rgba(c) for c in pix]);thumbs.append((r['part'],im))
        if slot==20: face=im.copy()
        report.append(dict(part=r['part'],model_id=r['model'],texture_id=r['texture'],palette_id=r['palette'],layers=applied,geometry_override=slot not in HAND))
    field.sort();assert len(field)==56
    costumes=[]
    for i in range(4):
        fn=f'c{i}.bin';(model/fn).write_bytes(target);costumes.append({'descriptor':fn,'keep':[596],'fields':field})
    (model/'model.json').write_text(json.dumps({'format':1,'about':'Experimental Freem model conversion; same captured costume repeated four times','files':paths,'costumes':costumes},indent=2))
    # Required selection photo: source face texture crop, not a verified portrait render.
    im=face.convert('RGB').resize((64,64),Image.Resampling.NEAREST);q=im.quantize(colors=16,dither=Image.Dither.NONE);p=q.getpalette();pal=[((p[i*3]>>3)<<11)|((p[i*3+1]>>3)<<6)|((p[i*3+2]>>3)<<1)|1 for i in range(16)];ix=list(q.getdata());(out/'photo.bin').write_bytes(struct.pack('>16H',*pal)+bytes((ix[i]<<4)|ix[i+1] for i in range(0,len(ix),2)))
    wrestler={'id':'freem_misawa_model_test','name':'MITSUHARU MISAWA','short_name':'MISAWA','nick':None,'based_on':'chris_benoit','height':13,'weight':143,'size':64,'model':'model/model.json','video':0,'class':'wrestler','about':'Experimental model-only test; moveset inherited from Chris Benoit, NOT converted from VPW2.'}
    (out/'wrestler.json').write_text(json.dumps(wrestler,indent=2));
    sheet=Image.new('RGB',(600,((len(thumbs)+3)//4)*138),'#202020');draw=ImageDraw.Draw(sheet)
    for i,(name,im) in enumerate(thumbs):
        x=(i%4)*150;y=(i//4)*138;im.thumbnail((128,108),Image.Resampling.NEAREST);im=im.resize((im.width*min(2,128//im.width,108//im.height),im.height*min(2,128//im.width,108//im.height)),Image.Resampling.NEAREST);sheet.paste(im,(x+(150-im.width)//2,y+4),im);draw.text((x+6,y+116),name,fill='white')
    sheet.save(out.parent.parent.parent/'texture_preview.png')
    (out.parent.parent.parent/'conversion_report.json').write_text(json.dumps({'parts':report,'fields':len(field),'unique_files':len(paths),'warnings':['Experimental palette composition; tint flags and mirror handling unverified','Hand geometry uses native No Mercy','One captured attire repeated','Portrait is a face-texture crop','Moveset inherited from Chris Benoit','Not run in game']},indent=2))
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('capture');a.add_argument('output');args=a.parse_args();build(args.capture,args.output)
