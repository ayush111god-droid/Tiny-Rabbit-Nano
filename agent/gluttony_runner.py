#!/usr/bin/env python3
import argparse,hashlib,json,os,pathlib as P,subprocess as S,time
def tmp():
 for z in sorted(P.Path("/sys/class/thermal").glob("thermal_zone*/temp")):
  try:
   v=int(z.read_text().strip());v=v/1000 if v>200 else float(v)
   if 15<v<110:return round(v,1)
  except Exception:pass
 return 35.0
def pick_flags(lbin):
 h=S.run([lbin,"--help"],capture_output=True,text=True,timeout=15)
 txt=(h.stdout or "")+(h.stderr or "")
 fl=["--temp","0.0"]
 if "--no-display-prompt" in txt:fl.append("--no-display-prompt")
 if "--single-turn" in txt:fl.append("--single-turn")
 elif "-no-cnv" in txt:fl.append("-no-cnv")
 return fl
def ask(lbin,fl,mp,pr,thr):
 cmd=[lbin,"-m",mp,"-p",pr,"-n","16","-t",str(thr)]+fl
 p=S.run(cmd,stdin=S.DEVNULL,capture_output=True,text=True,timeout=90)
 return (p.stdout or "").strip()
def run(cfg_p,golden_p,out_d,limit,dry):
 cfg=json.loads(P.Path(cfg_p).read_text())
 lbin,mods=cfg.get("runner",""),cfg.get("models",[])
 if not dry and not lbin:raise SystemExit("No runner in runtime_config.json. Build llama-cli & re-run auto_adapt.py")
 tasks=json.loads(P.Path(golden_p).read_text())[:limit]
 out=P.Path(out_d);out.mkdir(parents=True,exist_ok=True)
 fl=[] if dry else pick_flags(lbin)
 rep,seen={"ts":int(time.time()),"dry":dry,"limit":len(tasks),"teachers":[]},set()
 for m in mods:
  ok,lines=0,[]
  for t in tasks:
   tc=tmp()
   while tc>=45.0:print(f"[THERMAL {tc}C] cooling 15s...");time.sleep(15);tc=tmp()
   thr=2 if tc>=41.0 else max(2,min(4,cfg.get("cpu",4)//2))
   pred=t["answer"] if dry else ask(lbin,fl,m["path"],t["prompt"],thr)
   hit=t["answer"].lower() in pred.lower()
   ok+=int(hit)
   h=hashlib.sha256((t["prompt"]+"|"+pred).encode()).hexdigest()
   if hit and h not in seen:
    seen.add(h);lines.append(json.dumps({"id":t.get("id",0),"cat":t.get("cat",t.get("category","gen")),"prompt":t["prompt"],"resp":pred,"src":m["name"]}))
  pct=round(100.0*ok/max(1,len(tasks)),1)
  stem=P.Path(m["name"]).stem
  (out/f"{stem}_distilled.jsonl").write_text("\n".join(lines)+("\n" if lines else ""))
  row={"model":m["name"],"mb":m["mb"],"score":f"{ok}/{len(tasks)}","pct":pct,"gate":"PASS" if pct>=85.0 else "BELOW_GATE","kept":len(lines)}
  rep["teachers"].append(row);print(json.dumps(row))
 (out/"campaign_report.json").write_text(json.dumps(rep,indent=2))
if __name__=="__main__":
 ap=argparse.ArgumentParser()
 ap.add_argument("--cfg",default="agent/runtime_config.json")
 ap.add_argument("--golden",default="agent/golden_50.json")
 ap.add_argument("--out",default="gluttony/shards")
 ap.add_argument("--limit",type=int,default=50)
 ap.add_argument("--dry-run",action="store_true")
 a=ap.parse_args();run(a.cfg,a.golden,a.out,a.limit,a.dry_run)
