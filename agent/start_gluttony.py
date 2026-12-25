#!/usr/bin/env python3
import pathlib as P,subprocess as S,sys
def run(cmd):
 print(f"\n>>> {' '.join(cmd)}",flush=True)
 if S.run(cmd).returncode!=0: raise SystemExit(f"Step failed: {cmd}")
run([sys.executable,"agent/auto_adapt.py"])
run([sys.executable,"agent/gluttony_omega.py"])
run([sys.executable,"agent/gluttony_crusher.py","--offline","agent","hardware","gluttony/shards","gluttony/inbox"])
b=P.Path("build/test_p110")
if b.is_file():
 for wf in sorted(P.Path("vault/weights").glob("*.trw158")): run([str(b),str(wf)])
print("\n=== GLUTTONY LIVE & READY! Start chatting: python3 agent/tiny_rabbit_chat.py ===",flush=True)
