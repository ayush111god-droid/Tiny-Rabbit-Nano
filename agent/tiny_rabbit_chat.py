#!/usr/bin/env python3
import json,pathlib as P,re,struct,subprocess as S,sys,time,zlib
def load_vault(vp="vault/smriti/sutra_atoms.trbin"):
 p=P.Path(vp)
 if not p.exists(): return []
 raw=p.read_bytes()
 if raw[:4]!=b"TRSA": return []
 n,crc=struct.unpack("<II",raw[6:14]); pay=raw[14:]
 return json.loads(zlib.decompress(pay)) if (zlib.crc32(pay)&0xFFFFFFFF)==crc else []
def search_vault(atoms,query,k=3):
 t0=time.perf_counter(); qk=set(re.findall(r"[a-zA-Z0-9_+#]{2,}",query.lower())); scored=[]
 for a in atoms:
  ov=len(qk.intersection(a.get("kws",[])))
  if ov>0: scored.append((ov*10+a.get("pramana",0)*0.1,a))
 scored.sort(key=lambda x:-x[0])
 return [x[1] for x in scored[:k]],round((time.perf_counter()-t0)*1000,3)
def pick_model(models,query):
 ql=query.lower()
 want="ds-coder" if any(w in ql for w in("code","python","c++","cpp","bug","function","script","html")) else (
      "math" if any(w in ql for w in("math","solve","calc","equation","integral","prime","sqrt")) else (
      "science" if any(w in ql for w in("physics","chemistry","biology","atom","gravity","space","science")) else "general"))
 for m in models:
  if want in m["name"].lower(): return m
 return models[0] if models else None
def ask_llm(runner,mpath,prompt,ntok=128):
 h=S.run([runner,"--help"],capture_output=True,text=True,timeout=10); txt=(h.stdout or "")+(h.stderr or "")
 fl=["--temp","0.2","-c","512"]
 if "--single-turn" in txt: fl.append("--single-turn")
 elif "-no-cnv" in txt: fl.append("-no-cnv")
 if "--simple-io" in txt: fl.append("--simple-io")
 p=S.run(["nice","-n","19",runner,"-m",mpath,"-p",prompt,"-n",str(ntok),"-t","2"]+fl,stdin=S.DEVNULL,capture_output=True,text=True,timeout=120)
 out=(p.stdout or "").strip()
 return out.split(prompt,1)[-1].strip() if prompt in out else out
def main():
 cfg=json.loads(P.Path("agent/runtime_config.json").read_text()) if P.Path("agent/runtime_config.json").exists() else {}
 atoms=load_vault(); runner=cfg.get("runner",""); mods=cfg.get("models",[])
 print(f"Tiny Rabbit Brain Ready | Vault Atoms: {len(atoms)} | Models: {len(mods)} | Type 'exit' to quit")
 one=" ".join(sys.argv[1:]).strip()
 while True:
  q=one or input("\nYou> ").strip()
  if not q or q.lower() in("exit","quit"): break
  hits,ms=search_vault(atoms,q); ctx=" | ".join(" ".join(h["kws"][:10]) for h in hits)
  print(f"[VAULT {ms} ms] Keywords: {ctx or 'none'}")
  m=pick_model(mods,q)
  if runner and m:
   print(f"[ROUTER -> {m['name']}] thinking...",flush=True)
   print("Rabbit>",ask_llm(runner,m["path"],f"Keywords from memory: {ctx}\nQuestion: {q}\nAnswer concisely:"))
  else: print("Rabbit> (No runner/model loaded; vault-only mode)")
  if one: break
if __name__=="__main__": main()
