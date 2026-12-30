#!/bin/bash
# build.sh [version]: your own game's programs -> C -> Windows test program -> Xbox app (xbox/out/emp.msix) and the data files for the USB drive
set -e; cd "$(dirname "$0")"; source tools/env.sh; [ -f mods/Empires_DMW.exe ] || { echo "run setup.sh first"; exit 1; }
[ -f genf/.done ] || bash tools/convert.sh
bash tools/cc.sh genf objf /O2; OBJ=objf bash tools/rt.sh; [ -f emp_pc.exe ]
mkdir -p usb/EmpiresDMW; [ -f img/packs.txt ] || $PY xbox/mkpack.py usb/EmpiresDMW
OBJ=objf bash xbox/link.sh; [ -f xbox/pkg/App.exe ]; bash xbox/pack.sh ${1:-1.0.0.0}
echo "done: copy usb/EmpiresDMW to the USB drive, install xbox/out/emp.msix through the Xbox Device Portal"
