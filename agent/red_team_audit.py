#!/usr/bin/env python3
import glob,json,pathlib as P,re,shutil as U,subprocess as S,time
rep={"ts":int(time.time()),"findings":[],"stats":{}}
def add(sev,area,msg): rep["findings"].append({"sev":sev,"area":area,"msg":msg})
hpps=sorted(glob.glob("**/*.hpp",recursive=True))
pys=sorted(glob.glob("agent/*.py"))
rep["stats"]={"hpp_count":len(hpps),"py_count":len(pys),"phase_tests":len(glob.glob("tests/test_p*.cpp"))}
unsafe,noguard,stubs=0,0,0
for f in hpps:
 t=P.Path(f).read_text(errors="ignore")
 if "#pragma once" not in t and "#ifndef" not in t: noguard+=1
 if re.search(r"\b(strcpy|sprintf|gets|strcat)\s*\(",t): unsafe+=1
 if re.search(r"\b(TODO|FIXME|STUB|placeholder)\b",t,re.I): stubs+=1
if noguard: add("MED","cpp_headers",f"{noguard} headers missing include guard")
if unsafe: add("HIGH","cpp_safety",f"{unsafe} headers use unsafe C string calls")
if stubs: add("LOW","completeness",f"{stubs} headers contain TODO/stub markers")
all_cpp="".join(P.Path(f).read_text(errors="ignore") for f in hpps)
if "ed25519" not in all_cpp.lower() or "aes256" not in all_cpp.lower():
 add("HIGH","crypto","No real Ed25519/AES-256-CTR implementation in C++ headers (currently FNV-1a/XOR checksums)")
if "921600" not in all_cpp:
 add("MED","hardware_uart","Blueprint specifies 921600 baud COBS+CRC16 inter-board UART; headers default to 115200")
gr=P.Path("agent/gluttony_runner.py").read_text(errors="ignore") if P.Path("agent/gluttony_runner.py").exists() else ""
if "llama-server" not in gr:
 add("HIGH","mobile_perf","gluttony_runner reloads full 1GB GGUF per prompt via llama-cli; persistent llama-server per model gives 5-10x speedup & less RAM/heat")
cc=U.which("clang++") or U.which("g++")
if cc:
 s=P.Path("build/rt_bad.cpp"); s.parent.mkdir(parents=True,exist_ok=True)
 s.write_text("int main(){ int x = ; return 0; }\n")
 r=S.run([cc,"-std=c++17","-Werror",str(s),"-o","build/rt_bad"],capture_output=True)
 rep["stats"]["rollback_gate_rejects_bad_cpp"]=(r.returncode!=0)
 if r.returncode==0: add("CRIT","evolution","Compiler gate failed to reject broken C++!")
 s.unlink(missing_ok=True)
shards=sorted(glob.glob("gluttony/shards/*_distilled.jsonl"))
rows,empty=0,0
for sf in shards:
 for l in P.Path(sf).read_text().splitlines():
  if not l.strip(): continue
  rows+=1; d=json.loads(l)
  if len(d.get("resp","").strip())<1: empty+=1
rep["stats"]["shard_files"]=len(shards); rep["stats"]["distilled_rows"]=rows; rep["stats"]["empty_rows"]=empty
if empty: add("HIGH","gluttony_data",f"{empty} empty responses leaked into distilled shards")
P.Path("agent/red_team_report.json").write_text(json.dumps(rep,indent=2))
print(json.dumps(rep,indent=2))
