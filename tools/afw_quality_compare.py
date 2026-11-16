"""Compare the production CPU mirror with its pre-repair negative control.

Uses ray-traced truth; does not open the game, a GPU device, or OpenXR.
"""
import json, os, re, subprocess, sys
from pathlib import Path

exe=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
pattern=re.compile(r'\[([^\]]+)\].*?ladder as written: ghost (\d+) missing (\d+) wrong (\d+) black (\d+) err ([\d.]+)',re.S)
report=[]
for size in (192,384):
 for band in (False,True):
  runs=[]
  for repaired in (False,True):
   env={k:v for k,v in os.environ.items() if not k.startswith('AFW4_')}
   env.update(AFW4_GRID='3',AFW4_EARLY='0.5',AFW4_WORLD_EDGES=str(int(repaired)),AFW4_SAFE_FILL=str(int(repaired)),AFW4_EDGE_REFINE=str(int(repaired)))
   if band:env['AFW4_BAND']='1'
   log=subprocess.run([str(exe),str(size)],env=env,text=True,capture_output=True,check=True).stdout
   (out/f'quality-{size}-band{int(band)}-repair{int(repaired)}.log').write_text(log,encoding='utf-8')
   rows=[dict(case=m[0],ghost=int(m[1]),missing=int(m[2]),wrong=int(m[3]),black=int(m[4]),error=float(m[5])) for m in pattern.findall(log)]
   if len(rows)!=11:raise RuntimeError(f'expected 11 cases, got {len(rows)}')
   runs.append(rows)
  for old,new in zip(*runs):
   row=dict(size=size,band=band,case=old['case'],old=old,new=new)
   row['nonregression']=all(new[k]<=old[k] for k in ('ghost','missing','wrong','black','error'))
   report.append(row)
   print(f"{size} band={band} {old['case']}: wrong {old['wrong']} -> {new['wrong']}, error {old['error']} -> {new['error']}, {'PASS' if row['nonregression'] else 'REVIEW'}")
(out/'quality-comparison.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
sys.exit(0 if all(r['nonregression'] for r in report) else 1)
