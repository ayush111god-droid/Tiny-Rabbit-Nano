#!/usr/bin/env python3
import argparse,json,math,pathlib as P,struct,sys,time,urllib.request as R
sys.path.insert(0,str(P.Path(__file__).parent))
from gguf_dequant import parse_gguf,tbytes,dequant
def quant_b158(w):
 n=max(1,len(w)); gamma=sum(abs(x) for x in w)/n; inv=1.0/(gamma+1e-8)
 trits=[max(-1,min(1,int(round(x*inv)))) for x in w]
 dot=sum(a*(b*gamma) for a,b in zip(w,trits))
 na=math.sqrt(sum(a*a for a in w))+1e-12; nb=math.sqrt(sum((b*gamma)**2 for b in trits))+1e-12
 csim=dot/(na*nb); sig=sum(a*a for a in w)+1e-12; err=sum((a-b*gamma)**2 for a,b in zip(w,trits))+1e-12
 sqnr=10.0*math.log10(sig/err); sp=100.0*sum(1 for t in trits if t==0)/n
 out=bytearray()
 for i in range(0,len(trits),5):
  g=[t+1 for t in trits[i:i+5]]; g+=[1]*(5-len(g))
  out.append(g[0]+g[1]*3+g[2]*9+g[3]*27+g[4]*81)
 return bytes(out),gamma,csim,sqnr,sp
def refine(path,out_dir,sample_kb):
 t0=time.perf_counter(); p=P.Path(path); ver,meta,ts,doff=parse_gguf(path)
 picks=[t for t in ts if any(k in t["name"] for k in("attn_q","attn_k","attn_v","ffn_gate","ffn_down","token_embd"))][:16] or ts[:16]
 od=P.Path(out_dir); od.mkdir(parents=True,exist_ok=True); op=od/f"{p.stem}.trw158"
 tot_w,tot_b,csims,sqnrs,sps=0,0,[],[],[]
 with open(path,"rb") as f, op.open("wb") as wf:
  wf.write(b"TRW158\x00\x02"+struct.pack("<IH",len(picks),ver))
  for t in picks:
   f.seek(doff+t["off"]); raw=f.read(min(sample_kb*1024,tbytes(t)))
   w=[x for x in dequant(raw,t["type"]) if math.isfinite(x) and abs(x)<1e6]
   if not w: continue
   pk,gm,cs,sq,sp=quant_b158(w); nb=t["name"].encode()[:64]
   wf.write(struct.pack("<BIffII",len(nb),t["type"],gm,cs,len(w),len(pk))+nb+pk)
   tot_w+=len(w); tot_b+=len(pk); csims.append(cs); sqnrs.append(sq); sps.append(sp)
 return {"model":p.name,"arch":meta.get("general.architecture","?"),"tensors":len(ts),"refined":len(csims),
         "weights":tot_w,"b158_kb":round(tot_b/1024,1),"ratio_vs_fp16":round((tot_w*2)/max(1,tot_b),2),
         "avg_cosine":round(sum(csims)/max(1,len(csims)),4),"avg_sqnr_db":round(sum(sqnrs)/max(1,len(sqnrs)),2),
         "sparsity_pct":round(sum(sps)/max(1,len(sps)),1),"ms":round((time.perf_counter()-t0)*1000,1),"out":str(op)}
def hunt_hf(q,lim):
 url=f"https://huggingface.co/api/models?search={q}&filter=gguf&sort=downloads&direction=-1&limit={lim}"
 with R.urlopen(R.Request(url,headers={"User-Agent":"TinyRabbitNano/3.1"}),timeout=15) as r: data=json.loads(r.read())
 return [{"id":m["id"],"downloads":m.get("downloads",0),"lic":[t for t in m.get("tags",[]) if "license:" in t]} for m in data]
if __name__=="__main__":
 ap=argparse.ArgumentParser(); ap.add_argument("--cfg",default="agent/runtime_config.json")
 ap.add_argument("--out",default="vault/weights"); ap.add_argument("--sample-kb",type=int,default=32)
 ap.add_argument("--hunt-hf",default=""); ap.add_argument("files",nargs="*"); a=ap.parse_args()
 if a.hunt_hf: print(json.dumps(hunt_hf(a.hunt_hf,8),indent=2))
 else:
  paths=a.files or [m["path"] for m in json.loads(P.Path(a.cfg).read_text()).get("models",[])]
  print(json.dumps([refine(x,a.out,a.sample_kb) for x in paths],indent=2))
