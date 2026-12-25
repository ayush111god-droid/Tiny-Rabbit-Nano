#!/usr/bin/env python3
import argparse,json,pathlib as P,re,shutil as U,subprocess as S,time
EXTS={".hpp",".h",".cpp",".c",".py",".ts",".js",".rs"}
IFACES={
 "ITokenizer":("token","vocab","bpe","spm","utf8","unicode"),
 "IQuantKernel":("quant","q4_0","q8_0","b158","trit","matmul","gemm","neon","simd","avx"),
 "ISequenceEngine":("attn","attention","rope","kv_cache","transformer","mamba","ssm","rmsnorm"),
 "IRetriever":("hdc","bloom","lsh","index","slab","fseek","lz4","crc32","wal","graph"),
 "IToolSkill":("uart","cobs","gpio","i2c","spi","web","http","aes","sha256","ed25519","render")}
def analyze_dir(root):
 files=[p for p in P.Path(root).rglob("*") if p.is_file() and p.suffix.lower() in EXTS and ".git" not in p.parts]
 hits={k:[] for k in IFACES}; funcs=0; lines=0
 for fp in files[:500]:
  txt=fp.read_text(errors="ignore"); lines+=txt.count("\n")+1
  funcs+=len(re.findall(r"^\s*(?:def |inline |static |struct |class |fn |function )",txt,re.M)); low=txt.lower()
  for iface,kws in IFACES.items():
   m=[w for w in kws if w in low]
   if len(m)>=2: hits[iface].append({"file":str(fp.relative_to(root)),"signals":m[:5]})
 lic="UNKNOWN"
 for lf in P.Path(root).glob("LICEN*"):
  lt=lf.read_text(errors="ignore")[:400].upper()
  lic="MIT" if "MIT" in lt else ("Apache-2.0" if "APACHE" in lt else ("BSD" if "BSD" in lt else lic))
 return {"source":str(root),"license":lic,"files":len(files),"lines":lines,"symbols":funcs,"mapped_plugins":{k:v[:8] for k,v in hits.items()}}
def evolve_adapter(rep):
 p=P.Path("evolution/evolved/e1803_code_absorption.hpp"); p.parent.mkdir(parents=True,exist_ok=True)
 bak=p.read_text() if p.exists() else None; mp=rep["mapped_plugins"]
 p.write_text(f'#pragma once\n#include <cstdint>\nnamespace tr::evolved{{\nstruct CodeAbsorptionE1803{{\n'
  f' static constexpr uint32_t kFiles={rep["files"]},kSymbols={rep["symbols"]},'
  f'kTok={len(mp["ITokenizer"])},kQuant={len(mp["IQuantKernel"])},kSeq={len(mp["ISequenceEngine"])},'
  f'kRet={len(mp["IRetriever"])},kTool={len(mp["IToolSkill"])};\n}};\n'
  f'inline bool e1803_check(){{return CodeAbsorptionE1803::kFiles>=1;}}\n}}\n')
 cc=U.which("clang++") or U.which("g++")
 if not cc: return "no_compiler"
 s,b=P.Path("build/e1803.cpp"),P.Path("build/e1803"); s.parent.mkdir(parents=True,exist_ok=True)
 s.write_text('#include "evolution/evolved/e1803_code_absorption.hpp"\nint main(){return tr::evolved::e1803_check()?0:1;}\n')
 if S.run([cc,"-std=c++17","-O2","-Wall","-Wextra","-Werror","-fno-exceptions","-fno-rtti","-I.",str(s),"-o",str(b)]).returncode or S.run([str(b)]).returncode:
  p.write_text(bak) if bak is not None else p.unlink(missing_ok=True); return "rolled_back"
 return "compiled_and_verified"
if __name__=="__main__":
 ap=argparse.ArgumentParser(); ap.add_argument("target"); a=ap.parse_args()
 tgt,tmp_dir=a.target,None
 if tgt.startswith(("http://","https://")):
  tmp_dir=P.Path("gluttony/staging")/f"repo_{int(time.time())}"; tmp_dir.parent.mkdir(parents=True,exist_ok=True)
  S.run(["git","clone","--depth","1",tgt,str(tmp_dir)],check=True); tgt=str(tmp_dir)
 rep=analyze_dir(tgt); rep["cpp_evolve"]=evolve_adapter(rep)
 P.Path("vault").mkdir(exist_ok=True); P.Path("vault/code_absorption_report.json").write_text(json.dumps(rep,indent=2))
 if tmp_dir: U.rmtree(tmp_dir,ignore_errors=True)
 print(json.dumps(rep,indent=2))
