#!/usr/bin/env python3
import json,os,pathlib as P,platform,shutil as U,subprocess as S,time
def mem():
 try:return next(int(l.split()[1])//1024 for l in open("/proc/meminfo") if l.startswith("MemTotal:"))
 except Exception:return 4096
def tmp():
 for z in sorted(P.Path("/sys/class/thermal").glob("thermal_zone*/temp")):
  try:
   v=int(z.read_text().strip());v=v/1000 if v>200 else float(v)
   if 15<v<110:return round(v,1)
  except Exception:pass
 return 35.0
def fbin():
 for n in("llama-cli","llama-completion","ollama"):
  if U.which(n):return U.which(n)
 for b in(P.Path.home()/"llama.cpp/build/bin",P.Path.home()):
  for n in("llama-cli","llama-completion"):
   if(b/n).is_file()and os.access(b/n,os.X_OK):return str(b/n)
 return ""
def fgguf():
 out,seen=[],set()
 for r in(P.Path.home()/"storage/shared",P.Path("/sdcard"),P.Path.home()):
  if not r.exists():continue
  for dp,dns,fns in os.walk(r):
   if len(P.Path(dp).relative_to(r).parts)>=3:dns[:]=[]
   dns[:]=[d for d in dns if not d.startswith(".")and d not in("Android","llama.cpp")]
   for fn in fns:
    if fn.endswith(".gguf") and os.path.getsize(P.Path(dp)/fn)>=100*1048576:
     fp=str(P.Path(dp)/fn);rl=os.path.realpath(fp)
     if rl not in seen:seen.add(rl);out.append({"name":fn,"path":fp,"mb":round(os.path.getsize(fp)/1048576,1)})
 return sorted(out,key=lambda x:x["name"])
def evolve(c):
 p=P.Path("evolution/evolved/e1801_host_profile.hpp");p.parent.mkdir(parents=True,exist_ok=True)
 bak=p.read_text() if p.exists() else None
 p.write_text(f"#pragma once\n#include <cstdint>\nnamespace tr::evolved{{\nstruct HostProfile{{static constexpr uint32_t kCpu={c['cpu']},kRamMb={c['ram_mb']},kThr={c['threads']},kCtx={c['ctx']},kModels={len(c['models'])},kCapMb={c['cap_mb']};}};\ninline bool check(){{return HostProfile::kThr>=1&&HostProfile::kCtx>=512;}}\n}}\n")
 cc=U.which("clang++") or U.which("g++")
 if not cc:return "no_compiler"
 s,b=P.Path("build/e1801.cpp"),P.Path("build/e1801");s.parent.mkdir(parents=True,exist_ok=True)
 s.write_text('#include "evolution/evolved/e1801_host_profile.hpp"\nint main(){return tr::evolved::check()?0:1;}\n')
 if S.run([cc,"-std=c++17","-O2","-Wall","-Wextra","-Werror","-fno-exceptions","-fno-rtti","-I.",str(s),"-o",str(b)]).returncode or S.run([str(b)]).returncode:
  p.write_text(bak) if bak is not None else p.unlink(missing_ok=True);return "rolled_back"
 return "compiled_and_verified"
c,r,t=os.cpu_count()or 4,mem(),tmp()
fg=round(U.disk_usage(str(P.Path.home())).free/(1024**3),2)
cfg={"ts":int(time.time()),"arch":platform.machine(),"cpu":c,"ram_mb":r,"temp_c":t,"free_gb":fg,"threads":max(1,min(c//2,2 if t>=41 else c-1)),"ctx":2048 if r>=6000 else(1024 if r>=3500 else 512),"storage_mode":"INTERNAL_DYNAMIC_FS" if fg>=10 else "COMPACT_CHAKRA_SLABS","cap_mb":int(min(15360,max(512,fg*1024*0.25))),"runner":fbin(),"models":fgguf(),"pramana_pct":85.0}
cfg["cpp_evolve"]=evolve(cfg)
P.Path("agent/runtime_config.json").write_text(json.dumps(cfg,indent=2))
print(json.dumps(cfg,indent=2))
