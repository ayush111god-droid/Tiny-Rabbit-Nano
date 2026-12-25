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
 fl=["--temp","0.0","-c","512"]
 if "--single-turn" in txt:fl.append("--single-turn")
 elif "-no-cnv" in txt:fl.append("-no-cnv")
 if "--simple-io" in txt:fl.append("--simple-io")
 return fl
def ask(lbin,fl,mp,pr,thr,ntok):
 cmd=[lbin,"-m",mp,"-p",pr,"-n",str(ntok),"-t",str(thr)]+fl
 p=S.run(cmd,stdin=S.DEVNULL,capture_output=True,text=True,timeout=120)
 out=(p.stdout or "").strip()
 if pr in out:out=out.split(pr,1)[-1].strip()
 return out,p.returncode
def run(cfg_p,golden_p,out_d,limit,ntok,dry):
 cfg=json.loads(P.Path(cfg_p).read_text())
 lbin,mods=cfg.get("runner",""),cfg.get("models",[])
 if not dry and not lbin:raise SystemExit("No runner in runtime_config.json")
 tasks=json.loads(P.Path(golden_p).read_text())[:limit]
 out=P.Path(out_d);out.mkdir(parents=True,exist_ok=True)
 fl=[] if dry else pick_flags(lbin)
 rep,seen={"ts":int(time.time()),"dry":dry,"limit":len(tasks),"ntok":ntok,"teachers":[]},set()
 for m in mods:
  ok,errs,lines=0,0,[]
  for t in tasks:
   tc=tmp()
   while tc>=45.0:print(f"[THERMAL {tc}C] cooling 20s...");time.sleep(20);tc=tmp()
   thr=2 if tc>=41.0 else max(2,min(4,cfg.get("cpu",4)//2))
   if dry:pred,rc=t["answer"],0
   else:pred,rc=ask(lbin,fl,m["path"],t["prompt"],thr,ntok)
   errs+=int(rc!=0)
   hit=(rc==0) and (t["answer"].lower() in pred.lower())
   ok+=int(hit)
   h=hashlib.sha256((t["prompt"]+"|"+pred).encode()).hexdigest()
   if hit and h not in seen:
    seen.add(h);lines.append(json.dumps({"id":t.get("id",0),"cat":t.get("cat","gen"),"prompt":t["prompt"],"resp":pred[:300],"src":m["name"]}))
   if not dry:time.sleep(1)
  pct=round(100.0*ok/max(1,len(tasks)),1)
  (out/f"{P.Path(m['name']).stem}_distilled.jsonl").write_text("\n".join(lines)+("\n" if lines else ""))
  row={"model":m["name"],"mb":m["mb"],"score":f"{ok}/{len(tasks)}","pct":pct,"errs":errs,"gate":"PASS" if pct>=85.0 else "BELOW_GATE","kept":len(lines)}
  rep["teachers"].append(row);print(json.dumps(row),flush=True)
  if not dry:time.sleep(3)
 (out/"campaign_report.json").write_text(json.dumps(rep,indent=2))
if __name__=="__main__":
 ap=argparse.ArgumentParser()
 ap.add_argument("--cfg",default="agent/runtime_config.json")
 ap.add_argument("--golden",default="agent/golden_50.json")
 ap.add_argument("--out",default="gluttony/shards")
 ap.add_argument("--limit",type=int,default=5)
 ap.add_argument("--ntok",type=int,default=96)
 ap.add_argument("--dry-run",action="store_true")
 a=ap.parse_args();run(a.cfg,a.golden,a.out,a.limit,a.ntok,a.dry_run)
