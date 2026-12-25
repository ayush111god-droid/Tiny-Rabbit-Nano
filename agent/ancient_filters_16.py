#!/usr/bin/env python3
import hashlib,math,re,time,zlib
STOP={"the","a","an","is","are","was","were","be","to","of","and","in","that","it","for","on","with","as","at","by","from","this","or","but","not","so","we","you","can","will","just","very","have","has","had","do","does","did","into","out","about","than","then","also","our","your","their"}
DOMS=[("D05_QUANT",("quant","b158","trit","gguf","q4","weight","fp16")),("D23_CODE",("def","class","struct","inline","cpp","python","code","api","git")),
 ("D24_MATH",("math","sqrt","sin","cos","matrix","vector","prime","eq","sqnr")),("D28_SEC",("aes","sha256","crc","cobs","uart","key","sign","verify")),
 ("D13_MEM",("vault","hdc","slab","memory","index","cache","recall","lz4")),("D25_MULTI",("image","audio","3d","stl","wav","bmp","mesh","game"))]
def simhash64(kws):
 v=[0]*64
 for w in kws:
  h=int.from_bytes(hashlib.md5(w.encode()).digest()[:8],"little")
  for i in range(64): v[i]+=1 if (h>>i)&1 else -1
 out=0
 for i in range(64):
  if v[i]>=0: out|=(1<<i)
 return out
def entropy(s):
 if not s: return 0.0
 freq={c:s.count(c)/len(s) for c in set(s)}
 return -sum(p*math.log2(p) for p in freq.values())
class AncientFilter16:
 def __init__(self):
  self.exact,self.sims,self.seen_kw=set(),[],set()
  self.stats={"in":0,"pass":0,"drop_exact":0,"drop_near":0,"drop_noise":0,"drop_sec":0}
 def run(self,text,src,kind="text"):
  self.stats["in"]+=1
  if re.search(r"(sk-[A-Za-z0-9]{20,}|ghp_[A-Za-z0-9]{20,}|BEGIN PRIVATE KEY)",text):
   self.stats["drop_sec"]+=1; return None
  toks=re.findall(r"[a-zA-Z0-9_+#.-]{2,}",text.lower())
  kws=list(dict.fromkeys(t for t in (x.strip(".-") for x in toks) if t and t not in STOP and not t.isdigit()))[:24]
  nums=list(dict.fromkeys(re.findall(r"\b\d+(?:\.\d+)?(?:%|kb|mb|gb|db|x|ms|hz)?\b",text.lower())))[:8]
  if len(kws)<2: self.stats["drop_noise"]+=1; return None
  sutra=" ".join(kws)
  if entropy(sutra)<2.5: self.stats["drop_noise"]+=1; return None
  sha=hashlib.sha256(sutra.encode()).hexdigest()
  if sha in self.exact: self.stats["drop_exact"]+=1; return None
  sh=simhash64(kws)
  if any((sh^old).bit_count()<=8 for old in self.sims[-2000:]):
   self.stats["drop_near"]+=1; return None
  self.exact.add(sha); self.sims.append(sh)
  pramana=min(100,45+len(kws)*2+len(nums)*5+(15 if kind in("code","weight") else 0))
  truth="TRUE" if pramana>=70 else ("UNKNOWN" if pramana>=50 else "CONFLICT")
  slot=(int(sha[:4],16)%1800)+1; dom="D01_CORE"
  for dname,dkws in DOMS:
   if any(any(dk in k for dk in dkws) for k in kws): dom=dname; break
  novel=sum(1 for k in kws if k not in self.seen_kw); surprise=round(novel/max(1,len(kws)),3)
  self.seen_kw.update(kws)
  layer="L3_WEIGHT_EXPERT" if kind=="weight" else ("L4_CODE_SKILL" if kind=="code" else ("L1_REFLEX" if surprise>=0.7 and pramana>=80 else "L2_SMRITI_SLAB"))
  self.stats["pass"]+=1
  return {"id":sha[:12],"slot":slot,"dom":dom,"layer":layer,"truth":truth,"pramana":pramana,
          "surprise":surprise,"kws":kws,"nums":nums,"src":src,"kind":kind,"crc":zlib.crc32(sutra.encode())&0xFFFFFFFF,"ts":int(time.time())}
