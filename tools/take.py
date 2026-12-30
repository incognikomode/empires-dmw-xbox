"""take.py <address>...: writes gen/fixes.c with those functions from gen2/, and empty answers for the calls that are data mistaken for code"""
import re,sys,glob
want=[f'{int(a,16):08X}' for a in sys.argv[1:]]; src={}
W=set(want); H=re.compile(r'^(?:static )?(?:void|uint32_t) sub_([0-9A-F]{8})\(void\)\n\{',re.M)
for f in glob.glob('gen2/recomp_0*.c'):   # one walk through each file; the old way searched it once for every address
    t=open(f,encoding='utf-8',errors='replace').read()
    for m in H.finditer(t):
        if m[1] in W: src[m[1]]=t[m.start():t.index('\n}\n',m.end())+3]
print('found',sorted(src),'missing',[a for a in want if a not in src])
have=set(re.findall(r'^void (sub_\w+)\(void\)',open('gen/recomp_stubs_unresolved.c').read(),re.M))
o='/* fixes.c: pieces the converter could not place at first */\n#define RECOMP_GENERATED_CODE\n#define RECOMP_NO_SIMD\n#include "recomp_funcs.h"\nextern void rt_die(const char*, uint32_t, uint32_t);\n'
calls=set(x for s in src.values() for x in re.findall(r'\bsub_[0-9A-F]{8}\b',s)); o+=''.join(f'void {c}(void);\n' for c in sorted(calls|have))
o+='\n'.join(src.values())+'\n'+''.join(f'void {h}(void) {{ rt_die("a piece that was not converted", 0x{h[4:]}u, 0); }}\n' for h in sorted(have) if h[4:] not in src)
open('gen/fixes.c','w').write(o)
