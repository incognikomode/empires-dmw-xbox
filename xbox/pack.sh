#!/bin/bash
# pack.sh <version>: the app as a signed package (contains converted game code: own console only, never to be shared)
set -e; source "$(dirname "$0")/../tools/env.sh"; cd "$ROOT/xbox"; CRT="$(ls -d "$VSROOT"/VC/Redist/MSVC/*/onecore/x64/Microsoft.VC*.CRT | sort -V | tail -1)"
for f in vcruntime140 vcruntime140_1 msvcp140 msvcp140_atomic_wait; do cp -u "$CRT/$f.dll" pkg/; done
rm -f pkg/App.exp pkg/App.lib; mkdir -p pkg/img; cp AppxManifest.xml ../LICENSE pkg/; cp ../img/{emp.xbe,code.txt,deps.txt,exports.txt,imports.txt,modules.txt,packs.txt,own.reg} pkg/img/; cp -r ../fonts pkg/img/
W="$(cygpath -w $PWD)"; pwsh -NoProfile -File package.ps1 "$W\\pkg" "$W\\out\\emp.msix" $1; ls -la out/emp.msix
