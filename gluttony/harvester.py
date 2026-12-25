#!/usr/bin/env python3
import argparse,hashlib,json,pathlib as P,re,shutil as U,struct,subprocess as S,sys,time,urllib.request as R,zlib
sys.path.insert(0,str(P.Path(__file__).parent))
import gluttony as G
EXTS={".py",".hpp",".h",".cpp",".c",".md",".txt",".json",".csv",".js",".ts"}
STOP={"the","a","an","is","are","was","were","be","to","of","and","in","that","it","for","on","with","as","at","by","from","this","or","but","not","so","we","you","can","will"}
VP,CP=P.Path("vault/smriti/sutra_atoms.trbin"),P.Path("gluttony/curiosity.json")
def load_atoms():
 if not VP.exists(): return []
 raw=VP.read_bytes()
 if raw[:4]!=b"TRSA": return []
 _,crc=struct.unpack("<II",raw[6:14]); pay=raw[14:]
 return json.loads(zlib.decompress(pay)) if (zlib.crc32(pay)&0xFFFFFFFF)==crc else []
def save_atoms(atoms):
 VP.parent.mkdir(parents=True,exist_ok=True)
 pay=zlib.compress(json.dumps(atoms,separators=(",",":")).encode(),9)
 VP.write_bytes(b"TRSA\x00\x01"+struct.pack("<II",len(atoms),zlib.crc32(pay)&0xFFFFFFFF)+pay)
def ingest_texts(items):
 atoms=load_atoms(); seen={a["id"] for a in atoms}; st={"added":0,"dup":0,"sec":0,"noise":0}
 for src,kind,txt in items:
  for i in range(0,len(txt),900):
   ch=txt[i:i+900]
   if re.search(r"(sk-[A-Za-z0-9]{20,}|ghp_[A-Za-z0-9]{20,}|BEGIN PRIVATE KEY)",ch): st["sec"]+=1; continue
   kws=list(dict.fromkeys(t.strip(".-") for t in re.findall(r"[a-zA-Z0-9_+#.-]{2,}",ch.lower()) if t.strip(".-") and t.strip(".-") not in STOP and not t.isdigit()))[:20]
   if len(kws)<3: st["noise"]+=1; continue
   sha=hashlib.sha256(" ".join(kws).encode()).hexdigest()[:12]
   if sha in seen: st["dup"]+=1; continue
   seen.add(sha); atoms.append({"id":sha,"kws":kws,"src":src,"kind":kind,"pramana":min(100,50+len(kws)*2),"ts":int(time.time())}); st["added"]+=1
 if st["added"]: save_atoms(atoms)
 st["total_vault"]=len(atoms); return st
def harvest_offline(paths):
 texts,orgs=[],[]
 for raw in paths:
  p=P.Path(raw)
  if not p.exists(): continue
  fs=[p] if p.is_file() else [x for x in p.rglob("*") if x.is_file() and x.suffix.lower() in EXTS and ".git" not in x.parts]
  for fp in fs[:150]:
   if fp.stat().st_size>512*1024: continue
   texts.append((fp.name,"code" if fp.suffix.lower() in{".py",".hpp",".h",".cpp",".c",".js",".ts"} else "text",fp.read_text(errors="ignore")))
   if fp.suffix.lower()==".py": orgs.extend(G.eat_code(str(fp)))
 return {"vault":ingest_texts(texts),"organs":orgs}
def fetch_online(tgt):
 if "github.com/" in tgt and tgt.count("/")>=4:
  tmp=P.Path("gluttony/staging")/f"gh_{int(time.time())}"; tmp.parent.mkdir(parents=True,exist_ok=True)
  try: S.run(["git","clone","--depth","1",tgt,str(tmp)],check=True,timeout=60); return harvest_offline([str(tmp)])
  finally: U.rmtree(tmp,ignore_errors=True)
 url=f"https://huggingface.co/api/models?search={tgt[3:].replace(' ','+')}&filter=gguf&limit=10" if tgt.startswith("hf:") else (f"https://www.reddit.com/r/{tgt[7:]}/hot.json?limit=15" if tgt.startswith("reddit:") else (f"https://en.wikipedia.org/api/rest_v1/page/summary/{tgt[5:].replace(' ','_')}" if tgt.startswith("wiki:") else tgt))
 with R.urlopen(R.Request(url,headers={"User-Agent":"TinyRabbitNano/3.1"}),timeout=15) as r:
  return {"vault":ingest_texts([(tgt[:50],"online",re.sub(r"<[^>]+>"," ",r.read().decode("utf-8","replace")))]),"organs":[]}
def log_curiosity(q,reason="vault_miss"):
 CP.parent.mkdir(parents=True,exist_ok=True)
 items=json.loads(CP.read_text()) if CP.exists() else []
 if q.strip() and not any(x["q"].lower()==q.strip().lower() for x in items):
  items.append({"q":q.strip(),"reason":reason,"ts":int(time.time())}); CP.write_text(json.dumps(items[-200:],indent=2))
 return len(items)
if __name__=="__main__":
 ap=argparse.ArgumentParser(); sub=ap.add_subparsers(dest="cmd")
 p1=sub.add_parser("offline"); p1.add_argument("paths",nargs="+")
 p2=sub.add_parser("online"); p2.add_argument("target")
 p3=sub.add_parser("curious"); p3.add_argument("query",nargs="*"); a=ap.parse_args()
 if a.cmd=="offline": print(json.dumps(harvest_offline(a.paths),indent=2))
 elif a.cmd=="online": print(json.dumps(fetch_online(a.target),indent=2))
 elif a.cmd=="curious": print(json.dumps({"logged":log_curiosity(" ".join(a.query))}) if a.query else (CP.read_text() if CP.exists() else "[]"))
