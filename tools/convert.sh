#!/bin/bash
# convert.sh: your own game's programs -> C (gen/, and the quicker genf/); the result is game code, never share it
set -e -o pipefail; source "$(dirname "$0")/env.sh"; cd "$ROOT"; list() { grep "^$1" port/pieces.txt | cut -d' ' -f$2-; }
$PY tools/merge.py
$PY - $(list seeds 2) <<'P'
import json,sys
s=json.load(open('img/seeds.json')); s+=[{'start':f'0x{int(a,16):08X}'} for a in sys.argv[1:]]; json.dump(sorted(s,key=lambda x:int(x['start'],16)),open('img/seeds2.json','w'),indent=0)
P
lift() { ( cd xboxrecomp; D=$W/$3; $PY -m tools.disasm $W/img/emp.xbe -o $D/disasm --seed-functions $W/img/$1.json; $PY -m tools.func_id $W/img/emp.xbe --functions $D/disasm/functions.json --strings $D/disasm/strings.json --xrefs $D/disasm/xrefs.json -o $D/func_id; $PY -m tools.recomp $W/img/emp.xbe --all --split-lines 30000 --disasm-dir $D/disasm --func-id-dir $D/func_id -o $D/recomp --icall-sites $D/recomp/icall_sites.json --gen-dir $W/$2 --game-name Empires ) > $2.log 2>&1 || { echo "conversion $2 failed"; tail -5 $2.log; return 1; }; }
rm -rf gen gen2 gen5 genf; mkdir -p gen gen2 genf
lift seeds gen work & a=$!; lift seeds2 gen2 work2 & b=$!; wait $a; wait $b
$PY tools/take.py $(list take 2)
while read -r k n l; do case $k in piece) $PY tools/piece.py $n $l | tail -2;; redo) REDO=1 $PY tools/piece.py $n $l | tail -2;; esac; done < port/pieces.txt
$PY tools/patch.py; $PY tools/flagfix.py; $PY tools/fastgen.py gen genf; cp gen/recomp_{dispatch,hle,stubs_unresolved}.c genf/; $PY tools/flatfix.py
touch genf/.done
