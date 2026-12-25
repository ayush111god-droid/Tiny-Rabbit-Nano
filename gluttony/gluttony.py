#!/usr/bin/env python3
import argparse,ast,hashlib,importlib.util,json,pathlib as P,re,subprocess as S,sys,time
BANNED={"os","subprocess","shutil","socket","eval","exec","__import__","open","system","popen","compile","getattr","setattr","globals","locals","builtins","ctypes","sys"}
ORG_DIR=P.Path("gluttony/organs"); MAP_P=ORG_DIR/"organ_map.json"
def load_map():
 ORG_DIR.mkdir(parents=True,exist_ok=True)
 return json.loads(MAP_P.read_text()) if MAP_P.exists() else {}
def save_map(m): MAP_P.write_text(json.dumps(m,indent=2))
def is_safe_ast(node):
 for sub in ast.walk(node):
  if isinstance(sub,ast.Name) and sub.id in BANNED: return False
  if isinstance(sub,ast.Attribute) and (sub.attr in BANNED or sub.attr.startswith("__")): return False
  if isinstance(sub,(ast.Import,ast.ImportFrom)):
   for a in sub.names:
    if a.name.split(".")[0] in BANNED: return False
 return True
def extract_fn(raw,name):
 m=re.search(r"```(?:python)?\s*\n(.*?)```",raw,re.S|re.I)
 body=m.group(1) if m else raw
 idx=body.find(f"def {name}(")
 if idx>=0: body=body[idx:]
 else: body=f"def {name}("+body.lstrip()
 lines=body.splitlines(); out=[lines[0]]
 for l in lines[1:]:
  if l.strip() and not l.startswith((" ","\t")): break
  out.append(l)
 return "\n".join(out).strip()
def sandbox_verify(code,fn_name,test_expr=""):
 guard="import resource\ntry:\n resource.setrlimit(resource.RLIMIT_CPU,(3,3))\n resource.setrlimit(resource.RLIMIT_AS,(256*1024*1024,256*1024*1024))\nexcept Exception: pass\n"
 tc=guard+code+"\n"+(f"assert {test_expr}\n" if test_expr else f"assert callable({fn_name})\n")
 r=S.run([sys.executable,"-I","-c",tc],env={},capture_output=True,text=True,timeout=6)
 return r.returncode==0,(r.stderr or r.stdout).strip()
def assimilate(name,code,origin,test_expr=""):
 om=load_map(); sha=hashlib.sha256(re.sub(r"\s+","",code).encode()).hexdigest()[:12]
 if name in om or any(v["sha"]==sha for v in om.values()): return {"skill":name,"status":"SKIP_ALREADY_OWNED"}
 try: tree=ast.parse(code)
 except SyntaxError as e: return {"skill":name,"status":"REJECT_SYNTAX","err":str(e),"sample":code[:140]}
 if not is_safe_ast(tree): return {"skill":name,"status":"REJECT_UNSAFE_CHANAKYA"}
 ok,msg=sandbox_verify(code,name,test_expr)
 if not ok: return {"skill":name,"status":"REJECT_SANDBOX_FAIL","err":msg[:200]}
 fp=ORG_DIR/f"{name}.py"; fp.write_text(code+"\n")
 om[name]={"file":str(fp),"sha":sha,"origin":origin,"test":test_expr,"ts":int(time.time())}
 save_map(om); return {"skill":name,"status":"ASSIMILATED","file":str(fp)}
def eat_code(path):
 p=P.Path(path); files=[p] if p.is_file() else list(p.rglob("*.py")); res=[]
 for fp in files[:100]:
  txt=fp.read_text(errors="ignore")
  try: tree=ast.parse(txt)
  except Exception: continue
  lines=txt.splitlines()
  for node in tree.body:
   if isinstance(node,ast.FunctionDef) and not node.name.startswith("_"):
    res.append(assimilate(node.name,"\n".join(lines[node.lineno-1:node.end_lineno]),fp.name))
 return res
def eat_model(name,desc,test_expr):
 cfg=json.loads(P.Path("agent/runtime_config.json").read_text())
 runner=cfg.get("runner",""); mods=cfg.get("models",[])
 m=next((x for x in mods if "coder" in x["name"].lower()),mods[0] if mods else None)
 if not runner or not m: return {"skill":name,"status":"NO_RUNNER_OR_MODEL"}
 err_ctx=""
 for attempt in range(1,3):
  pr=f"Write a pure Python function `def {name}(...)` that will {desc}. It must pass `{test_expr}`. No os/subprocess/open/sys. {err_ctx} Reply with a ```python code block only."
  p=S.run(["nice","-n","19",runner,"-m",m["path"],"-p",pr,"-n","200","-t","2","-c","512","--temp","0.1","--single-turn","--simple-io"],
          stdin=S.DEVNULL,capture_output=True,text=True,timeout=120)
  out=(p.stdout or "").strip()
  if pr in out: out=out.split(pr,1)[-1]
  code=extract_fn(out,name)
  res=assimilate(name,code,f"{m['name']}#try{attempt}",test_expr)
  if res["status"] in("ASSIMILATED","SKIP_ALREADY_OWNED"): return res
  err_ctx=f"Previous attempt failed: {res.get('err',res['status'])}. Fix it."
 return res
def exec_organ(name,args):
 om=load_map()
 if name not in om: raise SystemExit(f"Organ '{name}' not owned. Owned: {list(om.keys())}")
 spec=importlib.util.spec_from_file_location(name,om[name]["file"])
 mod=importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
 parsed=[json.loads(a) if a.lstrip("-").isdigit() or a.startswith(("[","{",'"')) else a for a in args]
 t0=time.perf_counter(); out=getattr(mod,name)(*parsed)
 print(json.dumps({"organ":name,"args":parsed,"result":out,"ms":round((time.perf_counter()-t0)*1000,3)}))
if __name__=="__main__":
 ap=argparse.ArgumentParser(); sub=ap.add_subparsers(dest="cmd")
 p1=sub.add_parser("eat-code"); p1.add_argument("path")
 p2=sub.add_parser("eat-model"); p2.add_argument("name"); p2.add_argument("desc"); p2.add_argument("test")
 p3=sub.add_parser("exec"); p3.add_argument("name"); p3.add_argument("args",nargs="*")
 sub.add_parser("organs"); a=ap.parse_args()
 if a.cmd=="eat-code": print(json.dumps(eat_code(a.path),indent=2))
 elif a.cmd=="eat-model": print(json.dumps(eat_model(a.name,a.desc,a.test),indent=2))
 elif a.cmd=="exec": exec_organ(a.name,a.args)
 else: print(json.dumps(load_map(),indent=2))
