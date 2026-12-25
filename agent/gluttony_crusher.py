#!/usr/bin/env python3
import argparse,json,pathlib as P,re,shutil as U,struct,subprocess as S,sys,time,urllib.request as R,zlib
sys.path.insert(0,str(P.Path(__file__).parent))
from ancient_filters_16 import AncientFilter16
EXTS={".hpp",".h",".cpp",".c",".py",".md",".txt",".json",".csv",".js",".ts"}
def fetch_online(url):
 if "github.com/" in url and url.count("/")>=4 and not url.endswith((".json",".txt",".md")):
  tmp=P.Path("gluttony/staging")/f"gh_{int(time.time())}"; tmp.parent.mkdir(parents=True,exist_ok=True)
  S.run(["git","clone","--depth","1",url,str(tmp)],check=True)
  out=[(fp.name,"code",fp.read_text(errors="ignore")) for fp in list(tmp.rglob("*"))[:200] if fp.is_file() and fp.suffix.lower() in EXTS and fp.stat().st_size<512000]
  U.rmtree(tmp,ignore_errors=True); return out
 if url.startswith("reddit:"): url=f"https://www.reddit.com/r/{url.split(':',1)[1]}/hot.json?limit=25"
 elif url.startswith("hf:"): url=f"https://huggingface.co/api/models?search={url.split(':',1)[1]}&filter=gguf&limit=15"
 with R.urlopen(R.Request(url,headers={"User-Agent":"TinyRabbitNano/3.1"}),timeout=15) as r:
  return [(url[:60],"online",re.sub(r"<[^>]+>"," ",r.read().decode("utf-8","replace")))]
def reason_and_enchant(atoms):
 kw_idx,gaps={},[]
 for a in atoms:
  for k in a["kws"][:8]: kw_idx.setdefault(k,[]).append(a["id"])
 for a in atoms:
  links=list(dict.fromkeys(oid for k in a["kws"][:8] for oid in kw_idx.get(k,[]) if oid!=a["id"]))[:6]
  a["links"]=links; a["triples"]=[[a["kws"][0],"relates_to",k] for k in a["kws"][1:4]]
  a["enchant_score"]=min(100,a["pramana"]+len(links)*3)
  if a["truth"]!="TRUE" or len(links)==0: gaps.append({"id":a["id"],"dom":a["dom"],"kws":a["kws"][:5]})
 return atoms,gaps
def verify_and_evolve(fstats,gaps):
 p=P.Path("evolution/evolved/e1804_crusher_state.hpp"); p.parent.mkdir(parents=True,exist_ok=True)
 bak=p.read_text() if p.exists() else None
 p.write_text(f"#pragma once\n#include <cstdint>\nnamespace tr::evolved{{\nstruct CrusherE1804{{\n"
  f" static constexpr uint32_t kIn={fstats['in']},kPass={fstats['pass']},kDedup={fstats['drop_exact']+fstats['drop_near']},kGaps={len(gaps)};\n}};\n"
  f"inline bool e1804_check(){{return CrusherE1804::kPass>=1;}}\n}}\n")
 cc=U.which("clang++") or U.which("g++")
 if not cc: return "no_compiler"
 s,b=P.Path("build/e1804.cpp"),P.Path("build/e1804"); s.parent.mkdir(parents=True,exist_ok=True)
 s.write_text('#include "evolution/evolved/e1804_crusher_state.hpp"\nint main(){return tr::evolved::e1804_check()?0:1;}\n')
 if S.run([cc,"-std=c++17","-O2","-Wall","-Wextra","-Werror","-fno-exceptions","-fno-rtti","-I.",str(s),"-o",str(b)]).returncode or S.run([str(b)]).returncode:
  p.write_text(bak) if bak is not None else p.unlink(missing_ok=True); return "rolled_back"
 return "compiled_and_verified"
def distribute(atoms,gaps):
 vd=P.Path("vault"); (vd/"smriti").mkdir(parents=True,exist_ok=True)
 (vd/"skills").mkdir(parents=True,exist_ok=True); (vd/"curiosity").mkdir(parents=True,exist_ok=True)
 layers={"L1_REFLEX":[],"L2_SMRITI_SLAB":[],"L3_WEIGHT_EXPERT":[],"L4_CODE_SKILL":[]}
 for a in atoms: layers[a["layer"]].append(a)
 pay=zlib.compress(json.dumps(atoms,separators=(",",":")).encode(),9)
 (vd/"smriti/sutra_atoms.trbin").write_bytes(b"TRSA\x00\x01"+struct.pack("<II",len(atoms),zlib.crc32(pay)&0xFFFFFFFF)+pay)
 (vd/"skills/absorbed_skills.json").write_text(json.dumps(layers["L4_CODE_SKILL"],indent=2))
 (vd/"curiosity/gaps.json").write_text(json.dumps(gaps[:100],indent=2))
 return {k:len(v) for k,v in layers.items()}
if __name__=="__main__":
 ap=argparse.ArgumentParser()
 ap.add_argument("--offline",nargs="*",default=["agent","hardware","gluttony/shards","gluttony/inbox"])
 ap.add_argument("--online",nargs="*",default=[])
 a=ap.parse_args(); flt=AncientFilter16(); atoms=[]
 for path in a.offline:
  p=P.Path(path)
  if not p.exists(): continue
  files=[p] if p.is_file() else [x for x in p.rglob("*") if x.is_file() and x.suffix.lower() in EXTS]
  for fp in files[:300]:
   kind="code" if fp.suffix.lower() in{".hpp",".h",".cpp",".c",".py",".js",".ts"} else "text"
   txt=fp.read_text(errors="ignore")
   for i in range(0,len(txt),900):
    at=flt.run(txt[i:i+900],fp.name,kind)
    if at: atoms.append(at)
 for u in a.online:
  for src,kind,txt in fetch_online(u):
   for i in range(0,len(txt),900):
    at=flt.run(txt[i:i+900],src,kind)
    if at: atoms.append(at)
 atoms,gaps=reason_and_enchant(atoms)
 ev=verify_and_evolve(flt.stats,gaps); dist=distribute(atoms,gaps)
 print(json.dumps({"filters_active":16,"filter_stats":flt.stats,"enchanted_atoms":len(atoms),"curiosity_gaps":len(gaps),"layers":dist,"cpp_evolve":ev},indent=2))
