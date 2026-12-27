#!/bin/bash
# rounds.sh <batch> <per category> <rounds>: make what is not made yet (or is another recipe now), compare, make those too alike again, until none is left. redo<batch>.json, b<batch>/made.json
cd /home/claude/work/presets; N=$1; E=$2; K=/home/claude/build24/TriadPresetKit_artefacts/Release/TriadPresetKit; [ -f redo$N.json ] || echo '{}' > redo$N.json; mkdir -p b$N; [ -f b$N/made.json ] || echo '{}' > b$N/made.json
for round in $(seq 1 $3); do
  python3 grow.py $N $E redo$N.json | tail -1; cp batch$N.json batch$N.now
  only=$(python3 -c "import json; m=json.load(open('b$N/made.json')); print(','.join(str(i+1) for i,r in enumerate(json.load(open('batch$N.now'))) if m.get(r['name'])!=r))")
  [ -z "$only" ] && { echo "none left"; break; }
  for p in 0 1; do HOME=$PWD/home$([ $p = 1 ] && echo 2) ../tools/xrun.sh $K make $PWD/batch$N.now $PWD/b$N $PWD/src $p/2 $only > b${N}_r$p.log 2>&1 & done; wait
  python3 - <<P
import json,re
m=json.load(open('b$N/made.json')); b=json.load(open('batch$N.now')); done={int(l.split()[0])-1 for p in (0,1) for l in open(f'b${N}_r{p}.log') if 'against the original' in l}
for i in done: m[b[i]['name']]=b[i]
json.dump(m,open('b$N/made.json','w')); print('round $round:',len(done),'made')
P
  grep -h '!!' b${N}_r?.log; python3 alike.py batch$N.now b$N redo$N.json | tee alike$N.log | sed -n '1p;$p'
done
echo ROUNDS DONE
