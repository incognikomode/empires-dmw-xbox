"""patch.py: our own changes in the converted code (gen/), before the quicker code is made from it"""
import glob
P=[ # (function, text before, text after, what goes between)
    ('sub_0059A10B', '\nvoid sub_0059A10B(void)\n{\n', '', '    { g_esp += 4; return; } /* our own: no loading window */\n'),
    ('sub_0059A146', '\nvoid sub_0059A146(void)\n{\n', '', '    { g_esp += 4; return; } /* our own: no loading window */\n'),
    ('sub_0059F153', '\nloc_0059F213: ;\n', '', '    MEM8(ebp + 8) = 1; /* the two company films are skipped */\n'),
    ('sub_00B9BC7B', '\nloc_00B9BCED: ;\n', '', '    eax = 0; /* the pointer follows the window position, not the raw mouse */\n'),
]
F={f:open(f,encoding='utf-8',errors='surrogateescape').read() for f in glob.glob('gen/recomp_0*.c')}
for fn,a,b,new in P:
    for f,t in F.items():
        i=t.find(f'\nvoid {fn}(void)\n{{')
        if i<0: continue
        e=t.index('\n}\n',i)+3; s=t[i:e]; assert s.count(a+b)==1,fn; F[f]=t[:i]+s.replace(a+b,a+new+b)+t[e:]; open(f,'w',encoding='utf-8',errors='surrogateescape',newline='\n').write(F[f]); print(fn,'changed'); break
    else: raise SystemExit(fn+' not found')
