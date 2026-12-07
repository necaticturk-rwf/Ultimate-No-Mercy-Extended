"""Read-only probe for WCW Saturday Night Remastered USA v1.0.
No third-party packages; no game assets written. Run in development environment.
"""
import argparse, hashlib, json, struct
from pathlib import Path

SHA1 = 'da9f80bbc2179267538cc46fffc29fd3da2b2ec8'
SHA256 = '53e9f548a364da34c311a1e74b0ca775325d70ef76e23f22f6b1b161fe56063d'
FILE_TABLE, FILE_COUNT, FILE_BASE = 0x3E00000, 0x2878, 0x144AA0
ROSTER, ROSTER_COUNT = 0x800411B0, 0x4C
# The second mapping is an empirically matched window, not a verified DMA extent.
SEGMENTS = ((0x80000400, 0x1000, 0x144AA0-0x1000),
            (0x80400000, 0x1EFE000, 0x8000))

def probe(b):
    def require(ok, msg):
        if not ok: raise ValueError(msg)
    require(len(b)==0x4000000 and b[:4]==bytes.fromhex('80371240'), 'Unexpected ROM size or byte order')
    require(hashlib.sha1(b).hexdigest()==SHA1 and hashlib.sha256(b).hexdigest()==SHA256, 'Unsupported ROM fingerprint')
    def off(a,n=1):
        for va,ro,size in SEGMENTS:
            if va<=a and a+n<=va+size: return ro+a-va
        raise ValueError(f'Unmapped pointer {a:#x} ({n} bytes)')
    def u32(a): return struct.unpack_from('>I',b,off(a,4))[0]
    t=struct.unpack_from(f'>{FILE_COUNT}I',b,FILE_TABLE)
    offsets=[x&~1 for x in t]
    require(offsets[0]==0 and all(x<y for x,y in zip(offsets,offsets[1:])), 'Invalid primary file table')
    require(FILE_BASE+offsets[-1]<=len(b), 'Primary table exceeds ROM')
    def file_info(i):
        if i==0: return None
        require(0<i<len(t), f'Invalid file ID {i}')
        start,end=FILE_BASE+offsets[i-1],FILE_BASE+offsets[i]
        return {'id':i,'rom_offset':f'0x{start:08X}','stored_size':end-start,'compressed':bool(t[i-1]&1)}
    records=[]
    for k in range(ROSTER_COUNT):
        p=u32(ROSTER+4*k); o=off(p,36); n=u32(p); a=off(n)
        end=b.find(b'\0',a,a+64)
        require(end>=0,'Unterminated name')
        name=b[a:end].decode('latin1')
        gid,ordinal,height,weight,moves,abilities=struct.unpack_from('>6H',b,o+4)
        ptrs=[u32(p+0x14+4*i) for i in range(4)]
        look_offsets=[off(x,0x24) for x in ptrs]
        mi,ai=file_info(moves),file_info(abilities)
        if mi or ai:
            require(mi and ai and mi['stored_size']==200 and ai['stored_size']==30 and not mi['compressed'] and not ai['compressed'],f'Unexpected moves/abilities layout at slot {k}')
        role='named_record' if mi else ('edit_placeholder' if 51<=k<=66 else 'empty_or_dummy')
        records.append({'slot':k,'source_id':f'0x{gid:04X}','ordinal':ordinal,'raw_name':name,'classification':role,'height_code':height,'weight_code':weight,'music_slot':b[o+16],'video_slot':b[o+17],'moves':mi,'abilities':ai,'look_rom_offsets':[f'0x{x:08X}' for x in look_offsets]})
    require(len({x['source_id'] for x in records})==ROSTER_COUNT,'Duplicate source IDs')
    named=sum(x['classification']=='named_record' for x in records)
    require(named==58,'Unexpected count')
    return {'sha1':SHA1,'sha256':SHA256,'rom_size':len(b),'header_title':b[32:52].decode('ascii').strip(),'primary_table':{'rom_offset':hex(FILE_TABLE),'entry_count':FILE_COUNT,'nonempty_ranges':FILE_COUNT-1,'data_base':hex(FILE_BASE),'data_end':hex(FILE_BASE+offsets[-1]),'compressed_ranges':sum(x&1 for x in t[:-1])},'unresolved_secondary_table_candidate':hex(FILE_TABLE+4*FILE_COUNT),'roster_count':len(records),'named_records_with_moves_and_abilities':named,'edit_placeholders':16,'empty_or_dummy':2,'records':records,'limitations':['Static references only; no runtime override or secondary table handling','No model, texture, animation, portrait, or moveset conversion','No game executable modified or tested']}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('rom',type=Path); p.add_argument('--out',type=Path,required=True); a=p.parse_args()
    report=probe(a.rom.read_bytes()); a.out.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8'); print(f"PASS: {report['roster_count']} records, {report['named_records_with_moves_and_abilities']} named records with validated file sizes")
