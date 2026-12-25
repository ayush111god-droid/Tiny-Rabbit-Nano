#!/usr/bin/env python3
import argparse,json,pathlib as P,shutil as U,time
ZONES=[
 "gluttony_models","exports","inbox","vault/boot_index","vault/experts",
 "vault/smriti","vault/wal","vault/mag",
 "shilpa_genesis/2a_ref_images","shilpa_genesis/2b_3d_octree",
 "shilpa_genesis/2c_video_deltas","shilpa_genesis/2d_audio_adpcm",
 "shilpa_genesis/2e_kreeda_games","shilpa_genesis/2f_sutra_skills",
]
def init_sd(root,prealloc_mb):
 r=P.Path(root); r.mkdir(parents=True,exist_ok=True)
 free_gb=round(U.disk_usage(str(r)).free/(1024**3),2)
 for z in ZONES: (r/z).mkdir(parents=True,exist_ok=True)
 slab=r/"vault/smriti/slab_00.bin"
 if prealloc_mb>0 and not slab.exists():
  with slab.open("wb") as f: f.seek(prealloc_mb*1024*1024-1); f.write(b"\x00")
 sb={"magic":"TRCH","version":3,"created":int(time.time()),"free_gb":free_gb,"zones":len(ZONES),"slab_00_mb":prealloc_mb}
 (r/"vault/boot_index/superblock.json").write_text(json.dumps(sb,indent=2))
 print(json.dumps(sb,indent=2))
if __name__=="__main__":
 ap=argparse.ArgumentParser(); ap.add_argument("root"); ap.add_argument("--slab-mb",type=int,default=0)
 a=ap.parse_args(); init_sd(a.root,a.slab_mb)
