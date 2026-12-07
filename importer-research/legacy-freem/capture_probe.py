"""Read-only VPW2 Freem Project64 model capture probe. NOT a playable UNM exporter."""
import argparse, csv, hashlib, json, struct, zipfile
from array import array
from pathlib import Path
from aki_importer import Rom, FILE_COUNT

DESCRIPTOR_SIZE=0x270
MODEL_BASE=0xA35D0
PARTS=['reserved','pelvis','stomach','chest','neck','head','left_shin','left_thigh','left_foot','left_palm','left_fingers','left_forearm','left_upper_arm','right_shin','right_thigh','right_foot','right_forearm','right_palm','right_fingers','right_upper_arm','face','mask_accessory','extra_1','extra_2','extra_3']
# 25 entries: initial unused entry plus 24 body/extra entries, per documented example.

def wordswap(data):
    if len(data)%4: raise ValueError('Unaligned data')
    a=array('I');a.frombytes(data);a.byteswap();return a.tobytes()

def read_state(path, rom):
    path=Path(path)
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            entries=[]
            for i in z.infolist():
                if i.is_dir() or i.file_size<0x400000 or i.file_size>0x900000:continue
                with z.open(i) as f:
                    if f.read(4)==bytes.fromhex('c8a6d823'):entries.append(i)
            if len(entries)!=1:raise ValueError('ZIP must contain exactly one supported Project64 state')
            data=z.read(entries[0])
    else:data=path.read_bytes()
    if data[:4]!=bytes.fromhex('c8a6d823'):raise ValueError('Not a supported Project64 .pj save state')
    size=struct.unpack_from('<I',data,4)[0]
    if size not in (0x400000,0x800000):raise ValueError('Unexpected RAM size')
    if len(data)<0x75c+size:raise ValueError('Truncated state')
    if data[8:72] not in (rom.data[:64],wordswap(rom.data[:64])):
        raise ValueError('State ROM header does not match the selected Freem ROM')
    return wordswap(data[0x75c:0x75c+size])

def parse_candidate(ram,slot):
    start=MODEL_BASE+(slot-1)*DESCRIPTOR_SIZE
    blob=ram[start:start+DESCRIPTOR_SIZE]
    if len(blob)!=DESCRIPTOR_SIZE:raise ValueError('Descriptor outside RAM')
    rows=[]
    for n,part in enumerate(PARTS):
        off=n*8
        m,t,p,unknown=struct.unpack_from('>4H',blob,off)
        rows.append(dict(part=part,offset=off,model=m,texture=t,palette=p,unknown=unknown))
    core=rows[1:21]
    valid=sum(1 for x in core if all(1<=x[k]<=FILE_COUNT for k in ('model','texture','palette')))
    if valid<15:raise ValueError(f'Slot {slot}: only {valid}/20 core entries have valid file IDs. Address may differ or wrestler is not loaded.')
    return blob,rows,valid

def capture(rom_path,state,out,slots=(1,2,3,4)):
    rom=Rom(rom_path);ram=read_state(state,rom);out=Path(out);out.mkdir(parents=True,exist_ok=False)
    manifests=[]
    for slot in slots:
        try:blob,rows,valid=parse_candidate(ram,slot)
        except ValueError as e:manifests.append({'slot':slot,'error':str(e)});continue
        folder=out/f'slot_{slot}';folder.mkdir();(folder/'descriptor_vpw2.bin').write_bytes(blob)
        assets=folder/'rom_files';assets.mkdir();ids=set()
        for row in rows:
            for k in ('model','texture','palette'):
                if 1<=row[k]<=FILE_COUNT:ids.add(row[k])
        # The remainder includes overlay palette/texture links and other flags.
        # Export plausible candidates, but never treat them as confirmed references.
        candidates=set()
        for offset in range(len(PARTS)*8,0x238,4):
            n=struct.unpack_from('>H',blob,offset)[0]
            if 1<=n<=FILE_COUNT:candidates.add(n)
            if 1<=n<FILE_COUNT:candidates.add(n+1)
        details=[]
        for i in sorted(ids|candidates):
            try:
                data=rom.file(i);(assets/f'{i:04X}.bin').write_bytes(data)
                details.append({'file_id':f'{i:04X}','bytes':len(data),'sha256':hashlib.sha256(data).hexdigest(),'status':'base_entry' if i in ids else 'overlay_candidate'})
            except Exception as e:details.append({'file_id':f'{i:04X}','error':str(e)})
        manifest={'slot':slot,'address':hex(0x80000000+MODEL_BASE+(slot-1)*DESCRIPTOR_SIZE),'valid_core_entries':valid,'base_entries':rows,'assets':details,'warning':'Candidate address and asset references need visual/real-state validation; this is not a No Mercy model.'}
        (folder/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8');manifests.append({'slot':slot,'core':valid,'assets':len(details)})
    (out/'capture_report.json').write_text(json.dumps({'rom_sha1':rom.sha1,'state':Path(state).name,'slots':manifests,'playable_unm':False},indent=2),encoding='utf-8')
    return manifests

def gui():
    import tkinter as tk
    from tkinter import filedialog,messagebox
    root=tk.Tk();root.withdraw()
    rom=filedialog.askopenfilename(title='Select Freem 2024/06/15 ROM',filetypes=[('Z64 ROM','*.z64')]);
    if not rom:return
    state=filedialog.askopenfilename(title='Select Project64 save state (.pj or .zip)');
    if not state:return
    parent=filedialog.askdirectory(title='Select output parent folder');
    if not parent:return
    out=Path(parent)/'Freem_model_capture'
    try:
        result=capture(rom,state,out)
        messagebox.showinfo('Capture report',str(out)+'\n'+json.dumps(result,indent=2))
    except Exception as e:messagebox.showerror('Capture failed',str(e))
    root.destroy()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom',nargs='?');p.add_argument('state',nargs='?');p.add_argument('--out');p.add_argument('--slot',type=int,choices=range(1,5),nargs='+');a=p.parse_args()
    if not a.rom:gui()
    elif not a.state or not a.out:p.error('Specify ROM, state and --out')
    else:print(json.dumps(capture(a.rom,a.state,a.out,a.slot or (1,2,3,4)),indent=2))
