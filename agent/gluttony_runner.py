#!/usr/bin/env python3
import argparse, glob, hashlib, json, pathlib, shutil, subprocess, time

GIB = 1024 ** 3; SD_CAP = 15 * GIB; T_CAP = 3 * GIB; C32K = 32768
def align32k(n): return ((n + C32K - 1) // C32K) * C32K
def temp_mc():
    vs = []
    for p in glob.glob("/sys/class/thermal/thermal_zone*/temp"):
        try:
            v = int(pathlib.Path(p).read_text().strip())
            if 10000 <= v <= 100000: vs.append(v)
        except Exception: pass
    return max(vs) if vs else 36000
def query(lbin, mp, prompt, thr):
    p = subprocess.run([lbin, "-m", mp, "-p", prompt, "-n", "16", "-t", str(thr),
                        "--temp", "0.0", "--no-display-prompt"], capture_output=True, text=True, timeout=60)
    return (p.stdout or "").strip()
def match(pred, exp):
    lo, ex = pred.strip().lower(), exp.lower()
    return ex == lo or ex in lo.split()[:6]
def run(models, lbin, golden, out_dir, dry=False):
    tasks = json.loads(pathlib.Path(golden).read_text())
    out = pathlib.Path(out_dir); out.mkdir(parents=True, exist_ok=True)
    seen, rep = set(), {"teachers": [], "total_sd_bytes": 0, "sd_cap_bytes": SD_CAP}
    for i, mp in enumerate(models[:5], 1):
        tm = temp_mc()
        if tm > 45000 and not dry:
            print(f"[THERMAL PAUSE {tm/1000:.1f}C] Cooling 15s..."); time.sleep(15)
        thr = 2 if tm >= 41000 else 4
        kept, ok_n = [], 0
        for t in tasks:
            pred = t["answer"] if dry else query(lbin, mp, t["prompt"], thr)
            if match(pred, t["answer"]):
                ok_n += 1
                h = hashlib.sha256(f"{t['id']}:{t['answer']}".encode()).hexdigest()[:16]
                if h not in seen:
                    seen.add(h); kept.append({"id": t["id"], "domain": t["domain"], "ans": t["answer"], "teacher": i, "h": h})
        pm = int((ok_n * 1000) / len(tasks))
        pay = "\n".join(json.dumps(x) for x in kept) + ("\n" if kept else "")
        (out / f"teacher_{i}_distilled.jsonl").write_text(pay)
        aln = align32k(len(pay.encode()))
        adm = (pm >= 850) and (aln <= T_CAP) and (rep["total_sd_bytes"] + aln <= SD_CAP)
        if adm: rep["total_sd_bytes"] += aln
        rep["teachers"].append({"id": i, "model": str(mp), "passed": ok_n, "total": len(tasks),
                                "pramana_pm": pm, "new_facts": len(kept), "aligned_b": aln, "admitted": adm})
        print(f"T{i} ({pathlib.Path(mp).name}): {ok_n}/{len(tasks)} ({pm/10:.1f}%) | new={len(kept)} | admitted={adm}")
    (out / "campaign_report.json").write_text(json.dumps(rep, indent=2) + "\n")
    print(f"Report saved | SD used: {rep['total_sd_bytes']} / {SD_CAP} B")
if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--models", nargs="+", default=["m1.gguf","m2.gguf","m3.gguf","m4.gguf","m5.gguf"])
    ap.add_argument("--llama-bin", default=shutil.which("llama-cli") or "llama-cli")
    ap.add_argument("--golden", default="agent/golden_50.json")
    ap.add_argument("--out", default="gluttony/shards")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args(); run(a.models, a.llama_bin, a.golden, a.out, a.dry_run)
