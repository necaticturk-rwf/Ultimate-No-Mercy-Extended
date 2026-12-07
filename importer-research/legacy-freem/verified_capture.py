"""Extract active match models from Freem 2024-06-15 Project64 state. Read-only."""
import argparse, hashlib, json, struct
from pathlib import Path
from capture_probe import read_state, parse_candidate, MODEL_BASE, DESCRIPTOR_SIZE
from aki_importer import Rom, FILE_COUNT

PLAYER_BASE=0x16C450
PLAYER_STRIDE=0x314
# VPW2 wrestler_modeltex.txt: after the 25 main records, paired
# palette/texture references; hair records are texture + explicit palette.
# Only the observed, documented overlay ranges are classified. Preserve all raw bytes.
HAIR={0x224:'side_hair',0x228:'neck_hair',0x22c:'front_hair',0x230:'facial_hair'}

def extract(rom_path,state_path,dest):
    rom=Rom(rom_path); ram=read_state(state_path,rom); dest=Path(dest); dest.mkdir(parents=True,exist_ok=False)
    ids={int(r['id4'],16):r for r in rom.rows}
    report={'rom_sha1':rom.sha1,'state':Path(state_path).name,'ram_bytes':len(ram),'active':[],'skipped':[],'ultimate_no_mercy_compatible':False}
    for slot in range(1,5):
        o=PLAYER_BASE+(slot-1)*PLAYER_STRIDE
        ident=struct.unpack_from('>H',ram,o+0x18)[0]
        if ident not in ids:
            report['skipped'].append({'slot':slot,'id4':f'{ident:04X}','reason':'inactive or unsupported roster ID'});continue
        r=ids[ident]; blob,rows,valid=parse_candidate(ram,slot)
        folder=dest/f'P{slot}_{r["short_name"]}';folder.mkdir(); assets=folder/'rom_files';assets.mkdir()
        (folder/'descriptor_vpw2.bin').write_bytes(blob)
        (folder/'player_record.bin').write_bytes(ram[o:o+PLAYER_STRIDE])
        (folder/'moves_vpw2.bin').write_bytes(rom.file(r['moves_file_id']))
        (folder/'parameters_vpw2.bin').write_bytes(rom.file(r['parameters_file_id']))
        refs={}; pairs=[]
        def add(n,label):
            if n==0:return
            if not 1<=n<=FILE_COUNT:raise ValueError(f'Invalid asset reference {n:04X}')
            refs.setdefault(n,[]).append(label)
        for row in rows:
            for key in ('model','texture','palette'):
                add(row[key],row['part']+':'+key)
        for off in range(0xc8,0x224,4):
            a,b=struct.unpack_from('>HH',blob,off)
            if a or b:
                pair={'offset':f'0x{off:03X}','first':f'{a:04X}','second_raw':f'{b:04X}','type':'overlay palette + adjacent texture candidate'}
                if 1<=a<FILE_COUNT:
                    add(a,f'overlay@{off:03X}:palette_candidate');add(a+1,f'overlay@{off:03X}:texture_candidate')
                pairs.append(pair)
        for off,label in HAIR.items():
            a,b=struct.unpack_from('>HH',blob,off)
            if a or b:
                pairs.append({'offset':f'0x{off:03X}','first':f'{a:04X}','second_raw':f'{b:04X}','type':label})
                if a:
                    add(a,label+':texture');add(b,label+':palette')
                # A palette may be present even with a disabled layer.
                elif b and b<=FILE_COUNT:add(b,label+':inactive_palette')
        files=[]
        for n,labels in sorted(refs.items()):
            data=rom.file(n);(assets/f'{n:04X}.bin').write_bytes(data)
            files.append({'id':f'{n:04X}','bytes':len(data),'sha256':hashlib.sha256(data).hexdigest(),'references':labels})
        for i in range(4):
            a=(r['attire_index']+i)*49;(folder/f'attire_{i+1}_vpw2.bin').write_bytes(rom.costumes[a:a+49])
        manifest={'profile':r,'slot':slot,'descriptor_address':f'0x{0x80000000+MODEL_BASE+(slot-1)*DESCRIPTOR_SIZE:08X}','core_valid':valid,'base_entries':rows,'overlays':pairs,'assets':files,'limitations':['Only the model loaded in the supplied state is captured.','Overlay fields retain raw values; color and layer composition not validated.','No conversion to No Mercy model or moveset format.']}
        (folder/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
        report['active'].append({'slot':slot,'name':r['name'],'id4':r['id4'],'core_valid':valid,'unique_assets':len(files),'overlay_records':len(pairs)})
    (dest/'capture_report.json').write_text(json.dumps(report,indent=2),encoding='utf-8');return report
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom');p.add_argument('state');p.add_argument('output');a=p.parse_args();print(json.dumps(extract(a.rom,a.state,a.output),indent=2))
