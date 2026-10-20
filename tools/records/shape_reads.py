#!/usr/bin/env python3
"""Rewrite read-only GAME_REF(Shape_X, addr)->member accesses, for the placeholder shapes made of plain members,
as ((type)stream_word|long|byte(addr + offset)) using the offsets in the shapes.h comments. Check each file with
objdiff.sh afterwards (revert the ones that grow): shape_reads.py [FILE...]"""
import re,sys,glob
sh=open('src/game/shapes.h').read()
shapes={}
for m in re.finditer(r'typedef struct GAME_PACKED (Shape_\w+) \{\n(.*?)\n\} \1;',sh,re.S):
    body=m[2]
    if 'union' in body or 'struct' in body: continue
    mem={}
    ok=True
    for l in body.split('\n'):
        mm=re.match(r'\s*(u?int(?:8|16|32)_t) (\w+); /\* ([+-][0-9A-F]+) \*/',l)
        if not mm:
            if l.strip() and not re.match(r'\s*(u?int\d+_t) \w+\[',l): ok=False
            continue
        t,n,off=mm[1],mm[2],mm[3]
        off=int(off,16) if off[0]=='+' else -int(off[1:],16)
        mem[n]=(t,off)
    if ok and mem: shapes[m[1]]=mem
fn={'int8_t':'stream_byte','uint8_t':'stream_byte','int16_t':'stream_word','uint16_t':'stream_word','int32_t':'stream_long','uint32_t':'stream_long'}
total=0
files=sys.argv[1:] or glob.glob('src/**/*.c',recursive=True)
pat=re.compile(r'GAME_REF\((Shape_\w+), ')
for path in files:
    s=open(path).read(); out=[]; i=0; n=0
    while True:
        m=pat.search(s,i)
        if not m: out.append(s[i:]); break
        j=m.end(); depth=1
        while depth:
            c=s[j]; depth+=(c=='(')-(c==')'); j+=1
        arg=s[m.end():j-1]
        fm=re.match(r'->(\w+)',s[j:])
        sp=shapes.get(m[1])
        am=re.match(r'\s*=(?!=)',s[j+fm.end():]) if (sp and fm and fm[1] in sp) else None
        if am:
            k=j+fm.end()+am.end(); d=0; e=k
            while True:
                c=s[e]
                if c in '([{': d+=1
                elif c in ')]}': d-=1
                elif c==';' and d==0: break
                e+=1
            expr=s[k:e].strip()
            t_,off=sp[fm[1]]
            a=arg if off==0 else '(%s) %s %du'%(arg,'+' if off>0 else '-',abs(off))
            fnw={'int8_t':'stream_store_byte','uint8_t':'stream_store_byte','int16_t':'stream_store_word','uint16_t':'stream_store_word','int32_t':'stream_store_long','uint32_t':'stream_store_long'}[t_]
            un={'int8_t':'uint8_t','int16_t':'uint16_t','int32_t':'uint32_t'}.get(t_,t_)
            out.append(s[i:m.start()]+'%s(%s, (%s)(%s))'%(fnw,a,un,expr)); i=e; n+=1
            continue
        if sp and fm and fm[1] in sp and not re.match(r'\s*([-+|&^*/]?=[^=]|\+\+|--)',s[j+fm.end():]) and not re.match(r'\s*(\[|\.)',s[j+fm.end():]):
            t,off=sp[fm[1]]
            a=arg if off==0 else '(%s) %s %du'%(arg,'+' if off>0 else '-',abs(off))
            out.append(s[i:m.start()]+'((%s)%s(%s))'%(t,fn[t],a)); i=j+fm.end(); n+=1
        else:
            out.append(s[i:j]); i=j
    t=''.join(out)
    if n:
        if '"game/stream.h"' not in t:
            if '#include "game/game_image.h"' in t: t=t.replace('#include "game/game_image.h"','#include "game/game_image.h"\n#include "game/stream.h"',1)
            else: t=t.replace('#include','#include "game/stream.h"\n#include',1)
        open(path,'w').write(t); print(path,n); total+=n
print('total',total)
