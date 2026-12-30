"""flagfix.py: carries the processor flags across the jumps between pieces (run once on gen/, after take.py and when no compile is running)"""
import re,glob
CMP='D294C5 D2FF63 D30579 D39C71 D3E5F7 D41AD3 D7101A D72B9B'.split()
FP='D4A9B6 D4AAB1 D4AB80 D4AC9D D4AE20 D4AEEC D4B230 D4B2DE D4B398'.split()   # after the C library's "load the number" helper: equal = not a normal number
OP={'jle':'(int32_t){a} <= (int32_t){b}','jg':'(int32_t){a} > (int32_t){b}','je':'{a} == {b}','jne':'{a} != {b}','jl':'(int32_t){a} < (int32_t){b}','jge':'(int32_t){a} >= (int32_t){b}'}; done=set(); ch=[]
CALL=re.compile(r'\bsub_00(%s)\(\); return;'%'|'.join(CMP))
for f in sorted(glob.glob('gen/recomp_0*.c'))+['gen/fixes.c']:
    t=o=open(f,encoding='utf-8',errors='surrogateescape').read()
    if 'g_fla' in t: continue
    out=[]; pos=0
    for m in re.finditer(r'^void sub_00([0-9A-F]{6})\(void\)\n\{.*?^\}\n',t,re.S|re.M):
        b=m[0]; x=m[1]
        if '_fa' in b: b=CALL.sub(lambda k:f'g_fla = _fa; g_flb = _fb; {k[0]}',b)
        if x in FP: b=b.replace('if (_flags /* je','if (((eax & 0x7FF00000u) == 0x7FF00000u) /* je',1)
        if x in CMP:
            b=b.replace('uint32_t _fa = 0, _fb = 0;','uint32_t _fa = g_fla, _fb = g_flb;',1).replace('int32_t _fas = 0, _fbs = 0;','int32_t _fas = (int32_t)g_fla, _fbs = (int32_t)g_flb;',1).replace('int _cf = 0;','int _cf = g_fla < g_flb;',1)
            b=re.sub(r'if \(_flags /\* (\w+)',lambda k:'if ('+OP[k[1]].format(a='g_fla',b='g_flb')+' /* '+k[1],b,count=1)
        if b!=m[0] and x in CMP+FP: done.add(x)
        out+=[t[pos:m.start()],b]; pos=m.end()
    t=''.join(out)+t[pos:]
    if t!=o:
        j=t.rindex('#include'); j=t.index('\n',j)+1; t=t[:j]+'extern uint32_t g_fla, g_flb;\n'+t[j:]; open(f,'w',encoding='utf-8',errors='surrogateescape',newline='\n').write(t); ch.append(f[-14:])
print(len(ch),*ch); print('not found:',[x for x in CMP+FP if x not in done])
