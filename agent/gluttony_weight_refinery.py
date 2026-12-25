#!/usr/bin/env python3
import argparse,json,os,pathlib as P,struct,time,zlib
GGUF_TYPES={0:1,1:1,2:2,3:2,4:4,5:4,6:4,7:1,10:8,11:8,12:8}
def rstr(f): n=struct.unpack("<Q",f.read(8))[0]; return f.read(n).decode("utf-8","replace")
def rval(f,t):
 if t==8: return rstr(f)
 if t==9:
  et,cnt=struct.unpack("<IQ",f.read(12))
  if et==8:
   for _ in range(cnt): n=struct.unpack("<Q",f.read(8))[0]; f.seek(n,1)
   return f"[str*{cnt}]"
  f.seek(GGUF_TYPES.get(et,4)*cnt,1); return f"[arr({et})*{cnt}]"
 fmt={0:"<B",1:"<b",2:"<H",3:"<h",4:"<I",5:"<i",6:"<f",7:"<?",10:"<Q",11:"<q",12:"<d"}[t]
 return struct.unpack(fmt,f.read(struct.calcsize(fmt)))[0]
def parse_gguf(path):
 with open(path,"rb") as f:
  if f.read(4)!=b"GGUF": raise ValueError("Not a GGUF file")
  ver,nt,nkv=struct.unpack("<IQQ",f.read(20))
  meta={}
  for _ in range(nkv):
   k=rstr(f); t=struct.unpack("<I",f.read(4))[0]; v=rval(f,t)
   if any(x in k for x in("architecture","name","block_count","embedding_length","head_count","vocab_size","file_type","alignment")): meta[k]=v
  tensors=[]
  for _ in range(nt):
   name=rstr(f); nd=struct.unpack("<I",f.read(4))[0]
   dims=struct.unpack(f"<{nd}Q",f.read(8*nd)); ggml_t,off=struct.unpack("<IQ",f.read(12))
   tensors.append({"name":name,"dims":list(dims),"type":ggml_t,"off":off})
  align=meta.get("general.alignment",32); pos=f.tell()
  return ver,meta,tensors,(pos+align-1)//align*align
def bytes_to_b158(raw):
 vals=[(b-128) for b in raw]; ma=sum(abs(v) for v in vals)/max(1,len(vals)); th=max(1.0,ma*0.5)
 trits=[2 if v>th else (0 if v<-th else 1) for v in vals]; out=bytearray()
 for i in range(0,len(trits),5):
  g=trits[i:i+5]+[1]*(5-len(trits[i:i+5])); out.append(g[0]+g[1]*3+g[2]*9+g[3]*27+g[4]*81)
 return bytes(out),round(ma,2)
def refine_gguf(path,out_dir,sample_kb):
 t0=time.perf_counter(); p=P.Path(path); ver,meta,tensors,data_off=parse_gguf(path)
 targets=[t for t in tensors if any(k in t["name"] for k in("attn_q","attn_k","attn_v","ffn_gate","ffn_down","token_embd"))][:16] or tensors[:16]
 od=P.Path(out_dir); od.mkdir(parents=True,exist_ok=True); out_p=od/f"{p.stem}.trw158"
 raw_tot,pack_tot=0,0
 with open(path,"rb") as f, out_p.open("wb") as wf:
  wf.write(b"TRW158\x00\x01"+struct.pack("<IH",len(targets),ver))
  for t in targets:
   f.seek(data_off+t["off"]); raw=f.read(sample_kb*1024)
   if not raw: continue
   b158,scale=bytes_to_b158(raw); comp=zlib.compress(b158,6); nb=t["name"].encode()[:64]
   wf.write(struct.pack("<BHfII",len(nb),t["type"],scale,len(raw),len(comp))+nb+comp)
   raw_tot+=len(raw); pack_tot+=len(comp)
 return {"model":p.name,"gguf_ver":ver,"arch":meta.get("general.architecture","?"),"tensors":len(tensors),
         "extracted":len(targets),"raw_kb":round(raw_tot/1024,1),"b158_kb":round(pack_tot/1024,1),
         "ratio_x":round(raw_tot/max(1,pack_tot),2),"ms":round((time.perf_counter()-t0)*1000,1),"out":str(out_p)}
if __name__=="__main__":
 ap=argparse.ArgumentParser()
 ap.add_argument("--cfg",default="agent/runtime_config.json")
 ap.add_argument("--out",default="vault/weights")
 ap.add_argument("--sample-kb",type=int,default=64)
 ap.add_argument("files",nargs="*")
 a=ap.parse_args()
 paths=a.files or [m["path"] for m in json.loads(P.Path(a.cfg).read_text()).get("models",[])]
 print(json.dumps([refine_gguf(x,a.out,a.sample_kb) for x in paths],indent=2))
