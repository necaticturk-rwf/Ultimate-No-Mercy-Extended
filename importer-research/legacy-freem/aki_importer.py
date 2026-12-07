"""Read-only source extractor for VPW2 Freem 2024-06-15.
This is NOT an Ultimate No Mercy format converter."""
import argparse, csv, hashlib, json, re, struct, unicodedata
from pathlib import Path

SHA1 = "2d7cfd5396c07aee566bf394537961f027e5e8e7"
BASE, TABLE, PROFILE, COUNT, FILE_COUNT = 0x152DF0, 0x130A794, 0x3FBE4, 98, 13090

def unpack_lzss(data):
    size = int.from_bytes(data[:4], "big")
    if not 0 < size <= 16*1024*1024:
        raise ValueError("Invalid compressed size")
    ring = bytearray(4096)
    w, p, result = 0xFEE, 4, bytearray()
    while len(result) < size:
        flag = data[p]; p += 1
        for bit in range(8):
            if len(result) == size: break
            if flag & (1 << bit):
                v = data[p]; p += 1
                result.append(v); ring[w] = v; w = (w + 1) & 4095
            else:
                x, y = data[p:p+2]; p += 2
                pos = x | ((y & 240) << 4)
                length = (y & 15) + 3
                for j in range(length):
                    if len(result) == size: break
                    v = ring[(pos+j)&4095]
                    result.append(v); ring[w] = v; w = (w+1)&4095
    return bytes(result)

class Rom:
    def __init__(self, path):
        self.path = Path(path)
        self.data = self.path.read_bytes()
        self.sha1 = hashlib.sha1(self.data).hexdigest()
        if len(self.data) != 33554432 or self.sha1 != SHA1:
            raise ValueError("Unsupported ROM. Use the exact Z64 Freem Edition 2024/06/15.")
        self.offsets = struct.unpack_from(">" + "I"*(FILE_COUNT+1), self.data, TABLE)
        assert BASE + (self.offsets[-1]&~1) == TABLE
        if any((a&~1)>=(b&~1) for a,b in zip(self.offsets,self.offsets[1:])):
            raise ValueError("Invalid file table")
        self.names = self.file(0x6C)
        self.costumes = self.file(0x6B)
        if len(self.costumes) != 99*4*49: raise ValueError("Unexpected costume size")
        count = int.from_bytes(self.names[:2],"big")//2
        self.text_offsets = struct.unpack_from(">"+"H"*count,self.names)
        self.rows = []
        for i in range(COUNT):
            off=PROFILE+i*20
            ident, idx, theme, call, h, weight, voice1, voice2, moves, params, attire, profile, unk = struct.unpack_from(">HH6B5H",self.data,off)
            if idx!=i+1 or attire+4>len(self.costumes)//49 or profile+1>=count:
                raise ValueError("Unexpected profile layout")
            self.rows.append(dict(id2=idx,id4=f"{ident:04X}",name=self.text(profile),short_name=self.text(profile+1),
                profile_offset=f"0x{off:06X}",theme_id=theme,name_call_id=call,height_code=h,weight_code=weight,
                voice1_code=voice1,voice2_code=voice2,moves_file_id=moves,parameters_file_id=params,
                attire_index=attire,name_index=profile,unknown=unk))
    def file(self,i):
        if not 1<=i<=FILE_COUNT: raise ValueError("Invalid file ID")
        a,b=self.offsets[i-1:i+1]
        block=self.data[BASE+(a&~1):BASE+(b&~1)]
        return unpack_lzss(block) if a&1 else block
    def text(self,i):
        start=self.text_offsets[i]
        end=self.names.find(b"\0",start)
        if end<0: end=len(self.names)
        return unicodedata.normalize("NFKC",self.names[start:end].decode("shift_jis"))
    def export(self, dest, ids):
        dest=Path(dest)
        dest.mkdir(parents=True, exist_ok=True)
        rows=[r for r in self.rows if r["id2"] in ids]
        if not rows: raise ValueError("No wrestlers selected")
        # Never replace a wrestler or an existing extraction.
        target=dest/"Freem_source_export"
        target.mkdir(exist_ok=False)
        for r in rows:
            slug=re.sub(r"[^a-z0-9]+","_",r["name"].lower()).strip("_")
            p=target/(f'{r["id2"]:03d}_{slug}')
            p.mkdir()
            off=int(r["profile_offset"],16)
            (p/"profile_vpw2.bin").write_bytes(self.data[off:off+20])
            attires=[]
            for n in range(4):
                start=(r["attire_index"]+n)*49
                block=self.costumes[start:start+49]
                (p/f"attire_{n+1}_vpw2.bin").write_bytes(block)
                attires.append(list(block))
            (p/"moves_vpw2.bin").write_bytes(self.file(r["moves_file_id"]))
            (p/"parameters_vpw2.bin").write_bytes(self.file(r["parameters_file_id"]))
            (p/"source.json").write_text(json.dumps({**r,"source_sha1":self.sha1,"attires_raw":attires,"ultimate_no_mercy_compatible":False},ensure_ascii=False,indent=2),encoding="utf-8")
        with (target/"roster.csv").open("w",encoding="utf-8-sig",newline="") as f:
            writer=csv.DictWriter(f,fieldnames=list(rows[0]))
            writer.writeheader();writer.writerows(rows)
        return target

def gui():
    import tkinter as tk
    from tkinter import ttk,filedialog,messagebox
    root=tk.Tk();root.title("AKI Wrestler Importer — Source Extractor Alpha");root.geometry("850x600")
    state={"rom":None}
    ttk.Label(root,text="AKI Wrestler Importer",font=("Segoe UI",20,"bold")).pack(pady=(16,3))
    ttk.Label(root,text="VPW2 Freem 2024/06/15 • source extraction only — not playable UNM packages").pack()
    status=tk.StringVar(value="Select the original patched .z64 file.")
    ttk.Label(root,textvariable=status,wraplength=800).pack(pady=8)
    frame=ttk.Frame(root);frame.pack(fill="both",expand=True,padx=20,pady=8)
    tree=ttk.Treeview(frame,columns=("id","name","short","moves","params"),show="headings",selectmode="extended")
    for k,label,width in [("id","Slot",60),("name","Wrestler",250),("short","Short name",140),("moves","Moves ID",90),("params","Params ID",90)]:
        tree.heading(k,text=label);tree.column(k,width=width,stretch=k=="name")
    scroll=ttk.Scrollbar(frame,orient="vertical",command=tree.yview);tree.configure(yscrollcommand=scroll.set)
    tree.pack(side="left",fill="both",expand=True);scroll.pack(side="right",fill="y")
    def load():
        file=filedialog.askopenfilename(filetypes=[("Z64 ROM","*.z64"),("All files","*.*")])
        if not file:return
        try:
            rom=Rom(file);state["rom"]=rom
            tree.delete(*tree.get_children())
            for r in rom.rows:tree.insert("","end",iid=str(r["id2"]),values=(r["id2"],r["name"],r["short_name"],f'{r["moves_file_id"]:04X}',f'{r["parameters_file_id"]:04X}'))
            status.set(f"{Path(file).name}: {len(rom.rows)} wrestlers verified.")
        except Exception as e:messagebox.showerror("ROM error",str(e))
    def export():
        if state["rom"] is None or not tree.selection():messagebox.showwarning("Select wrestlers","Load a ROM and select wrestlers first.");return
        dest=filedialog.askdirectory()
        if not dest:return
        try:
            target=state["rom"].export(dest,{int(i) for i in tree.selection()})
            messagebox.showinfo("Source files exported",str(target)+"\nNot ready for Ultimate No Mercy.")
        except Exception as e:messagebox.showerror("Export error",str(e))
    controls=ttk.Frame(root);controls.pack(pady=(0,16))
    ttk.Button(controls,text="Open ROM",command=load).pack(side="left",padx=4)
    ttk.Button(controls,text="Select all",command=lambda:tree.selection_set(tree.get_children())).pack(side="left",padx=4)
    ttk.Button(controls,text="Export selected source data",command=export).pack(side="left",padx=4)
    root.mainloop()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom",nargs="?")
    parser.add_argument("--out",type=Path)
    parser.add_argument("--ids",nargs="+",type=int)
    args=parser.parse_args()
    if not args.rom:gui();return
    rom=Rom(args.rom)
    if args.out:
        print(rom.export(args.out,set(args.ids or range(1,COUNT+1))))
    else:
        for r in rom.rows:print(f'{r["id2"]:3} {r["id4"]} {r["name"]}')
if __name__=="__main__":main()
