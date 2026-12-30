#!/bin/bash
# setup.sh "<your Empires: Dawn of the Modern World folder>": fetches the open toolkit, adds our changes, takes the programs out of your own game folder
set -e; source "$(dirname "$0")/tools/env.sh"; cd "$ROOT"; G="$1"; [ -f "$G/Empires_DMW.exe" ] || { echo 'usage: bash setup.sh "<folder with Empires_DMW.exe>"'; exit 1; }; G="$(cygpath -m "$(realpath "$G")")"
BASE=https://github.com/danfreitas97/turok-evolution-recomp; REV=3e5425b5f3b53b181d990db5a7b2309e28ec339d   # carries the xboxrecomp toolkit this port was made with
if [ ! -f xboxrecomp/.patched ]; then
	[ -d base/.git ] || { mkdir -p base; git -C base init -q; git -C base remote add origin $BASE; }
	git -C base config core.autocrlf false; git -C base fetch -q --depth 1 origin $REV; git -C base checkout -q -f FETCH_HEAD
	rm -rf "$ROOT/xboxrecomp"; cp -r base/xboxrecomp xboxrecomp; patch -d xboxrecomp -p3 --no-backup-if-mismatch -s < port/xboxrecomp.patch; touch xboxrecomp/.patched
fi
$PY -m pip install -q -r tools/requirements.txt
mkdir -p mods img; for f in Empires_DMW.exe "Low-Level Engine.dll" DX8HRTnLDisplay.dll "Miles Sound System Mixer.dll" Default.dll sxlrt233.dll msvcrt.dll MSVCP60.DLL "TCP Protocol.dll"; do cp "$G/$f" mods/; done
( cd mods; sha256sum -c --quiet ../port/files.sha256 ) || { echo "these are not the files of the GOG version this port was made with: only that one works"; exit 1; }
echo "$G" > game.txt; $PY tools/ownreg.py
mkdir -p fonts; for f in arial.ttf arialbd.ttf AGENCYR.TTF AGENCYB.TTF; do cp "/c/Windows/Fonts/$f" fonts/ 2>/dev/null || echo "font $f is not on this PC"; done
for f in AGENCYR:arial AGENCYB:arialbd; do [ -f fonts/${f%:*}.TTF ] || cp fonts/${f#*:}.ttf fonts/${f%:*}.TTF; done
echo "ready: now run  bash build.sh"
