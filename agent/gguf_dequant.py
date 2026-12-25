import math,struct
GT={0:1,1:1,2:2,3:2,4:4,5:4,6:4,7:1,10:8,11:8,12:8}
def rstr(f): n=struct.unpack("<Q",f.read(8))[0]; return f.read(n).decode("utf-8","replace")
def rval(f,t):
 if t==8: return rstr(f)
 if t==9:
  et,cnt=struct.unpack("<IQ",f.read(12))
  if et==8:
   for _ in range(cnt): f.seek(struct.unpack("<Q",f.read(8))[0],1)
   return f"[str*{cnt}]"
  f.seek(GT.get(et,4)*cnt,1); return f"[arr*{cnt}]"
 fmt={0:"<B",1:"<b",2:"<H",3:"<h",4:"<I",5:"<i",6:"<f",7:"<?",10:"<Q",11:"<q",12:"<d"}[t]
 return struct.unpack(fmt,f.read(struct.calcsize(fmt)))[0]
def parse_gguf(path):
 with open(path,"rb") as f:
  if f.read(4)!=b"GGUF": raise ValueError("Not GGUF")
  ver,nt,nkv=struct.unpack("<IQQ",f.read(20)); meta={}
  for _ in range(nkv):
   k=rstr(f); t=struct.unpack("<I",f.read(4))[0]; v=rval(f,t)
   if any(x in k for x in("architecture","block_count","embedding_length","alignment","file_type")): meta[k]=v
  ts=[]
  for _ in range(nt):
   nm=rstr(f); nd=struct.unpack("<I",f.read(4))[0]; dims=list(struct.unpack(f"<{nd}Q",f.read(8*nd)))
   gt,off=struct.unpack("<IQ",f.read(12)); ts.append({"name":nm,"dims":dims,"type":gt,"off":off})
  al=meta.get("general.alignment",32); pos=f.tell()
  return ver,meta,ts,(pos+al-1)//al*al
def tbytes(t):
 ne=1
 for d in t["dims"]: ne*=d
 gt=t["type"]
 if gt==0: return ne*4
 if gt==1: return ne*2
 if gt==2: return (ne//32)*18
 if gt==8: return (ne//32)*34
 if gt==12: return (ne//256)*144
 return max(1024,ne//2)
def dequant(raw,gtype):
 if gtype==0: n=len(raw)//4; return list(struct.unpack(f"<{n}f",raw[:n*4]))
 if gtype==1: n=len(raw)//2; return list(struct.unpack(f"<{n}e",raw[:n*2]))
 if gtype==2:
  out=[]
  for b in range(len(raw)//18):
   d=struct.unpack("<e",raw[b*18:b*18+2])[0]; qs=raw[b*18+2:b*18+18]
   for q in qs: out.append(((q&0xF)-8)*d)
   for q in qs: out.append((((q>>4)&0xF)-8)*d)
  return out
 if gtype==8:
  out=[]
  for b in range(len(raw)//34):
   d=struct.unpack("<e",raw[b*34:b*34+2])[0]
   for q in struct.unpack("<32b",raw[b*34+2:b*34+34]): out.append(q*d)
  return out
 if gtype==12:
  out=[]
  for b in range(len(raw)//144):
   d,dm=struct.unpack("<ee",raw[b*144:b*144+4]); qs=raw[b*144+16:b*144+144]
   for q in qs: out.append((q&0xF)*d-dm); out.append(((q>>4)&0xF)*d-dm)
  return out
 return [(b-128)/128.0 for b in raw]
