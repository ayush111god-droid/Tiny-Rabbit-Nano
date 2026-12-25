#!/usr/bin/env python3
import ast,importlib.util,json,pathlib as P,re,struct,subprocess as S,sys,time,zlib
sys.path.insert(0,str(P.Path(__file__).parent/"gluttony"))
import gluttony as G
def safe_math(expr):
 if not re.fullmatch(r"[0-9\s\+\-\*\/\%\(\)\.]+",expr): return None
 try:
  t=ast.parse(expr,mode="eval")
  if all(isinstance(n,(ast.Expression,ast.BinOp,ast.UnaryOp,ast.Constant,ast.Add,ast.Sub,ast.Mult,ast.Div,ast.Mod,ast.Pow,ast.USub,ast.UAdd)) for n in ast.walk(t)):
   return eval(compile(t,"","eval"),{"__builtins__":{}},{})
 except Exception: return None
 return None
def load_vault(vp="vault/smriti/sutra_atoms.trbin"):
 p=P.Path(vp)
 if not p.exists(): return []
 raw=p.read_bytes()
 if raw[:4]!=b"TRSA": return []
 _,crc=struct.unpack("<II",raw[6:14]); pay=raw[14:]
 return json.loads(zlib.decompress(pay)) if (zlib.crc32(pay)&0xFFFFFFFF)==crc else []
def search_vault(atoms,q,k=3):
 t0=time.perf_counter(); qk=set(re.findall(r"[a-zA-Z0-9_+#]{2,}",q.lower())); sc=[]
 for a in atoms:
  ov=len(qk.intersection(a.get("kws",[])))
  if ov>0: sc.append((ov*10+a.get("pramana",0)*0.1,a))
 sc.sort(key=lambda x:-x[0])
 return [x[1] for x in sc[:k]],round((time.perf_counter()-t0)*1000,3)
def try_organ(q):
 om=G.load_map(); parts=q.strip().split()
 if not parts: return None
 cmd=parts[1:] if parts[0].lower() in("run","exec","use") and len(parts)>1 else parts
 name=cmd[0]
 if name not in om: return None
 spec=importlib.util.spec_from_file_location(name,om[name]["file"])
 mod=importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
 args=[json.loads(a) if a.lstrip("-").isdigit() or a.startswith(("[","{",'"')) else a for a in cmd[1:]]
 t0=time.perf_counter(); res=getattr(mod,name)(*args)
 return {"organ":name,"result":res,"ms":round((time.perf_counter()-t0)*1000,3)}
def pick_model(mods,q):
 ql=q.lower()
 want="ds-coder" if any(w in ql for w in("code","python","c++","cpp","bug","function","script")) else (
      "math" if any(w in ql for w in("math","solve","calc","equation","prime","sqrt")) else (
      "science" if any(w in ql for w in("physics","chemistry","biology","atom","gravity","space","science")) else "general"))
 return next((m for m in mods if want in m["name"].lower()),mods[0] if mods else None)
def ask_llm(runner,mpath,prompt):
 p=S.run(["nice","-n","19",runner,"-m",mpath,"-p",prompt,"-n","140","-t","2","-c","512","--temp","0.2","--single-turn","--simple-io"],
         stdin=S.DEVNULL,capture_output=True,text=True,timeout=120)
 out=(p.stdout or "").strip()
 return out.split(prompt,1)[-1].strip() if prompt in out else out
def main():
 cfg=json.loads(P.Path("agent/runtime_config.json").read_text()) if P.Path("agent/runtime_config.json").exists() else {}
 atoms=load_vault(); runner=cfg.get("runner",""); mods=cfg.get("models",[])
 print(f"Tiny Rabbit Ready | Organs: {len(G.load_map())} | Vault: {len(atoms)} | Models: {len(mods)}")
 print("Commands: /organs | /eat-code <path> | /eat-model name|desc|assert | <organ> <args> | exit")
 one=" ".join(sys.argv[1:]).strip()
 while True:
  q=one or input("\nYou> ").strip()
  if not q or q.lower() in("exit","quit"): break
  if q=="/organs": print(json.dumps(G.load_map(),indent=2))
  elif q.startswith("/eat-code "): print(json.dumps(G.eat_code(q[10:].strip()),indent=2))
  elif q.startswith("/eat-model "):
   ps=[x.strip() for x in q[11:].split("|")]
   print(json.dumps(G.eat_model(*ps) if len(ps)==3 else {"err":"Use: /eat-model name|desc|assert"},indent=2))
  else:
   org=try_organ(q)
   if org is not None: print(f"[L1 ORGAN {org['ms']} ms] {org['organ']} -> {org['result']}")
   else:
    mv=safe_math(q)
    if mv is not None: print(f"[L1 MATH <0.1 ms] {mv}")
    else:
     hits,ms=search_vault(atoms,q); ctx=" | ".join(" ".join(h["kws"][:10]) for h in hits)
     print(f"[L2 VAULT {ms} ms] {ctx or 'no-match'}")
     m=pick_model(mods,q)
     if runner and m:
      print(f"[L3 {m['name']}] thinking...",flush=True)
      print("Rabbit>",ask_llm(runner,m["path"],f"Memory keywords: {ctx}\nQuestion: {q}\nAnswer concisely:"))
     else: print("Rabbit> (No local runner configured)")
  if one: break
if __name__=="__main__": main()
