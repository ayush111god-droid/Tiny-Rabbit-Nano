#!/usr/bin/env python3
import json,pathlib as P,shutil as U,subprocess as S,time
rep=json.loads(P.Path("gluttony/shards/campaign_report.json").read_text())
ts=sorted(rep.get("teachers",[]),key=lambda x:(-x["pct"],-x["kept"]))
tot_kept=sum(t["kept"] for t in ts)
best=ts[0]["model"] if ts else "none"
best_pct=int(round(ts[0]["pct"]*10)) if ts else 0
passed=sum(1 for t in ts if t["gate"]=="PASS")
p=P.Path("evolution/evolved/e1802_gluttony_weights.hpp");p.parent.mkdir(parents=True,exist_ok=True)
bak=p.read_text() if p.exists() else None
p.write_text(f'#pragma once\n#include <cstdint>\nnamespace tr::evolved{{\n'
 f'struct GluttonyE1802{{\n'
 f' static constexpr uint32_t kTeachers={len(ts)},kPassed={passed},kDistilledRows={tot_kept},kTopPctX10={best_pct};\n'
 f' static constexpr const char* kTopTeacher="{best}";\n}};\n'
 f'inline bool e1802_check(){{return GluttonyE1802::kTeachers>=1 && GluttonyE1802::kDistilledRows>=1 && GluttonyE1802::kTopPctX10>=500;}}\n}}\n')
cc=U.which("clang++") or U.which("g++")
st="no_compiler"
if cc:
 s,b=P.Path("build/e1802.cpp"),P.Path("build/e1802");s.parent.mkdir(parents=True,exist_ok=True)
 s.write_text('#include "evolution/evolved/e1802_gluttony_weights.hpp"\nint main(){return tr::evolved::e1802_check()?0:1;}\n')
 if S.run([cc,"-std=c++17","-O2","-Wall","-Wextra","-Werror","-fno-exceptions","-fno-rtti","-I.",str(s),"-o",str(b)]).returncode or S.run([str(b)]).returncode:
  p.write_text(bak) if bak is not None else p.unlink(missing_ok=True);st="rolled_back"
 else: st="compiled_and_verified"
out={"ts":int(time.time()),"top_teacher":best,"top_pct":best_pct/10.0,"passed_gate":passed,"total_distilled_rows":tot_kept,"cpp_evolve":st,"ranked":ts}
P.Path("evolution/evolved/e1802_report.json").write_text(json.dumps(out,indent=2))
print(json.dumps(out,indent=2))
