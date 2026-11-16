"""Replay complete local diagnostic windows through the production activity policy.
Does not launch the game or infer missing entry evidence from activity labels.
Usage: python tools/replay_scripted_activity.py LOG --runner EXE
"""
import argparse,collections,subprocess
from pathlib import Path
import analyze_scripted_actions as a
p=argparse.ArgumentParser(description=__doc__);p.add_argument('log',type=Path);p.add_argument('--runner',required=True,type=Path);p.add_argument('--fixture-partner',type=lambda x:int(x,0),default=0,help='Synthetic hostility proof for old recordings; also replaces known clash IDs. NOT live validation.');args=p.parse_args()
windows=list(a.read_windows(args.log.read_text(encoding='utf-8',errors='replace').splitlines()))
events={}; owners={};bad=[]
for index,w in enumerate(windows,1):
 if not w.complete:bad.append(index);continue
 for seq,e in w.events.items():events[seq]=e;owners.setdefault(seq,set()).add(index)
commands=[];samples=[];hero=0;scene=0;members=[];pending=None;partner=0;stand=0;proof_at=-10000
for seq,e in sorted(events.items()):
 ms,frame,thread,kind,subject,obj,identity,code,data=e
 if kind==a.POSE:
  if hero!=subject:hero=subject;members=[];scene=0
 elif kind==a.LAUNCH:
  if args.fixture_partner and identity in (0xa9ab2a9dfdfa1978,0x2102e0d22d5dca56):identity={0xa9ab2a9dfdfa1978:0x111111,0x2102e0d22d5dca56:0x222222}[identity]
  commands.append(f'L {subject:x} {obj:x} {identity:x} {frame} {ms+1}')
 elif kind==a.STOP:commands.append(f'S {obj:x}')
 elif kind==a.SCENE_CANDIDATE:scene=identity
 elif kind==a.ACTIVITY_GATE:
  partner=obj if data[0] and data[2] else 0;stand=int(data[1]);proof_at=ms
 elif kind==a.PAIR_SNAPSHOT:
  pending=(subject,identity,code,[])
  if not code:members=[]
 elif kind==a.PAIR_MEMBER and pending and subject==pending[0] and identity==pending[1]:
  pending[3].append((code,obj))
  if len(pending[3])==pending[2]:members=pending[3]
 if hero and kind in (a.POSE,a.SCENE_CANDIDATE,a.PAIR_MEMBER,a.PAIR_SNAPSHOT):
  if kind==a.PAIR_SNAPSHOT and code:continue
  if kind==a.PAIR_MEMBER and len(pending[3])!=pending[2]:continue
  verified_partner=args.fixture_partner or (partner if ms-proof_at<=300 else 0)
  commands.append(f'O {hero:x} {scene:x} {len(members)}'+''.join(f' {key} {actor:x}' for key,actor in members)+f' {ms+1} {verified_partner:x} {stand}');samples.append((seq,owners[seq]))
r=subprocess.run([str(args.runner.resolve())],input='\n'.join(commands),text=True,capture_output=True,check=True)
results=list(map(int,r.stdout.split()));assert len(results)==len(samples)
counts=collections.defaultdict(collections.Counter)
for (_,indices),result in zip(samples,results):
 for i in indices:counts[i][['none','cutscene','bamboo','haiku','clash'][result]]+=1
for i,c in sorted(counts.items()):print(f'Window {i}: {dict(c)}')
print('Excluded incomplete windows:',bad)

if args.fixture_partner:print('SYNTHETIC fixture: known hashes replaced; hostility supplied by caller. Does not prove another boss uses this native contract.')
