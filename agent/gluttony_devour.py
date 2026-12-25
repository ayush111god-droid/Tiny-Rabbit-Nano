#!/usr/bin/env python3
import argparse,hashlib,json,os,pathlib as P,shutil as U,subprocess as S,time,urllib.request as R
EXTS={".txt",".md",".json",".jsonl",".py",".cpp",".hpp",".c",".h",".csv",".html",".js",".ts"}
def tmp():
 for z in sorted(P.Path("/sys/class/thermal").glob("thermal_zone*/temp")):
  try:
   v=int(z.read_text().strip());v=v/1000 if v>200 else float(v)
   if 15<v<110:return round(v,1)
  except Exception:pass
 return 35.0
def cool():
 tc=tmp()
 while tc>=43.0:print(f"[COOL {tc}C] 20s...",flush=True);time.sleep(20);tc=tmp()
def load_seen(vp):
 s=set()
 if vp.exists():
  for l in vp.read_text(errors="ignore").splitlines():
   try:s.add(json.loads(l)["sha"])
   except Exception:pass
 return s
def devour_files(paths,vp,seen):
 added=0
 with vp.open("a") as f:
  for raw in paths:
   p=P.Path(raw)
   files=[p] if p.is_file() else [x for x in p.rglob("*") if x.is_file() and x.suffix.lower() in EXTS]
   for fp in files:
    if fp.stat().st_size>10*1048576:continue
    txt=fp.read_text(errors="ignore")
    for i in range(0,len(txt),1200):
     ch=txt[i:i+1200].strip()
     if len(ch)<20:continue
     h=hashlib.sha256((fp.name+"|"+ch).encode()).hexdigest()
     if h in seen:continue
     seen.add(h);f.write(json.dumps({"sha":h,"type":"file","src":fp.name,"chunk":ch})+"\n");added+=1
     if added%25==0:time.sleep(0.05)
 return added
def ask_srv(port,pr,ntok):
 req=R.Request(f"http://127.0.0.1:{port}/completion",data=json.dumps({"prompt":pr,"n_predict":ntok,"temperature":0.0}).encode(),headers={"Content-Type":"application/json"})
 with R.urlopen(req,timeout=120) as r:return json.loads(r.read()).get("content","").strip()
def wait_srv(port,proc):
 for _ in range(90):
  if proc.poll() is not None:return False
  try:
   with R.urlopen(f"http://127.0.0.1:{port}/health",timeout=2) as r:
    if r.status==200:return True
  except Exception:time.sleep(1)
 return False
def devour_models(cfg,gp,vp,seen,lim,ntok,port):
 srv=U.which("llama-server") or str(P.Path.home()/"llama.cpp/build/bin/llama-server")
 if not P.Path(srv).is_file():print("Build llama-server first!");return 0
 tasks=json.loads(P.Path(gp).read_text())[:lim];added=0
 for m in cfg.get("models",[]):
  cool()
  proc=S.Popen(["nice","-n","19",srv,"-m",m["path"],"--host","127.0.0.1","--port",str(port),"-t","2","-c","512","--log-disable"],stdout=S.DEVNULL,stderr=S.DEVNULL)
  try:
   if not wait_srv(port,proc):print(f"[SKIP] {m['name']}",flush=True);continue
   ok,kept=0,0
   with vp.open("a") as f:
    for t in tasks:
     cool()
     hk=hashlib.sha256((m["name"]+"|"+t["prompt"]).encode()).hexdigest()
     if hk in seen:continue
     pred=ask_srv(port,t["prompt"],ntok);hit=t["answer"].lower() in pred.lower();ok+=int(hit)
     if hit:seen.add(hk);f.write(json.dumps({"sha":hk,"type":"model","src":m["name"],"q":t["prompt"],"a":pred[:300]})+"\n");kept+=1;added+=1
     time.sleep(0.3)
   print(json.dumps({"model":m["name"],"score":f"{ok}/{len(tasks)}","vault_added":kept}),flush=True)
  finally:
   proc.terminate()
   try:proc.wait(timeout=10)
   except Exception:proc.kill()
   time.sleep(3)
 return added
if __name__=="__main__":
 ap=argparse.ArgumentParser()
 ap.add_argument("--inbox",nargs="*",default=["gluttony/inbox"])
 ap.add_argument("--cfg",default="agent/runtime_config.json")
 ap.add_argument("--golden",default="agent/golden_50.json")
 ap.add_argument("--vault",default="gluttony/vault/knowledge_vault.jsonl")
 ap.add_argument("--limit",type=int,default=50)
 ap.add_argument("--ntok",type=int,default=96)
 ap.add_argument("--skip-models",action="store_true")
 a=ap.parse_args()
 vp=P.Path(a.vault);vp.parent.mkdir(parents=True,exist_ok=True);P.Path("gluttony/inbox").mkdir(parents=True,exist_ok=True)
 seen=load_seen(vp)
 fa=devour_files([x for x in a.inbox if P.Path(x).exists()],vp,seen)
 ma=0 if a.skip_models else devour_models(json.loads(P.Path(a.cfg).read_text()),a.golden,vp,seen,a.limit,a.ntok,8089)
 print(json.dumps({"files_devoured":fa,"model_rows_devoured":ma,"total_vault_entries":len(seen)}))
