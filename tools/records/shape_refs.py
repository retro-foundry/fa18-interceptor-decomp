#!/usr/bin/env python3
"""Replace a hoisted placeholder-shape pointer, `Shape_X *v = GAME_REF(Shape_X, ADDR);`, by stream_* reads/stores
at ADDR + member offset (offsets from shapes.h) at every use, when ADDR is a simple expression nobody assigns to
in the rest of the function and every use of `v` is `v->member` read or `v->member = expr;`.
    shape_refs.py [FILE...]      then check each file with objdiff.sh and the harnesses."""
import re,sys,glob,importlib.util,os
here=os.path.dirname(os.path.abspath(__file__))
spec=importlib.util.spec_from_file_location('shape_reads',os.path.join(here,'shape_reads.py'))
# reuse the shape table by exec'ing the module header (it builds `shapes`, `fn` and iterates files only when run)
src=open(os.path.join(here,'shape_reads.py')).read()
head=src[:src.index('total=0')]
ns={}; exec(compile(head,'shape_reads_head','exec'),ns)
shapes=ns['shapes']; fn=ns['fn']
STORE={'int8_t':'stream_store_byte','uint8_t':'stream_store_byte','int16_t':'stream_store_word','uint16_t':'stream_store_word','int32_t':'stream_store_long','uint32_t':'stream_store_long'}
UN={'int8_t':'uint8_t','int16_t':'uint16_t','int32_t':'uint32_t'}
DECL=re.compile(r'(?:^([ \t]*)|(?<=[{;] ))(?:const )?(Shape_\w+) \*(?:const )?(\w+) = GAME_REF\(\2, ([^;\n]+?)\);[ \t]*(?:/\*[^\n]*\*/)?[ \t]*(\n)?',re.M)
def addr(arg,off):
    return arg if off==0 else '(%s) %s %du'%(arg,'+' if off>0 else '-',abs(off))
total=0
for path in (sys.argv[1:] or glob.glob('src/**/*.c',recursive=True)):
    s=open(path).read(); n=0; pos=0
    while True:
        m=DECL.search(s,pos)
        if not m: break
        pos=m.end()
        shape,var,arg=m[2],m[3],m[4].strip()
        sp=shapes.get(shape)
        if not sp: continue
        simple=re.fullmatch(r'\w+|\(\w+\) - \d+u|\w+ \+ \d+u',arg)
        end=s.find('\n}\n',m.end()); end=len(s) if end<0 else end
        nxt=re.search(r'\*\s*(?:const )?%s\b\s*(?:=|;|,)'%var,s[m.end():end])   # a later declaration of the same name ends this one's uses
        if nxt: end=m.end()+nxt.start()
        body=s[m.end():end]
        uses=list(re.finditer(r'\b%s\b'%var,body))
        capture=None
        if not simple and len(uses)!=1:
            capture=var+'_addr'; arg_use=capture   # the address is captured once, as the pointer was
        else: arg_use=arg
        roots=set(re.findall(r'[A-Za-z_]\w*',arg)) if simple else set()
        assigned=any(re.search(r'(?<![\w])%s\b\s*(?:=(?!=)|\+=|-=|\+\+|--|\[)|(?:\+\+|--)\s*%s\b|&\s*%s\b'%(r,r,r),body) for r in roots if not r.isupper() and r not in ('u',))
        if assigned:
            if len(uses)==0: continue
            capture=var+'_addr'; arg_use=capture   # the address changes after the declaration: capture it, as the pointer did

        out=[]; i=0; ok=True
        for u in uses:
            tail=body[u.end():]
            fm=re.match(r'->([\w.]+)',tail)
            if u.start()<i: continue   # inside a store expression already converted
            if not fm or fm[1] not in sp: ok=False; break
            t,off=sp[fm[1]]; a=addr(arg_use,off); k=u.end()+fm.end()
            am=re.match(r'\s*=(?!=)',body[k:])
            if am:
                e=k+am.end(); d=0
                while True:
                    c=body[e]
                    if c in '([{': d+=1
                    elif c in ')]}': d-=1
                    elif c==';' and d==0: break
                    e+=1
                expr=body[k+am.end():e].strip()
                def rd(mm):
                    mt=sp.get(mm[1])
                    if not mt: raise KeyError
                    ty,of=mt; return '((%s)%s(%s))'%(ty,fn[ty],addr(arg_use,of))
                try: expr=re.sub(r'\b%s->([\w.]+)'%var,rd,expr)
                except KeyError: ok=False; break
                out.append(body[i:u.start()]+'%s(%s, (%s)(%s))'%(STORE[t],a,UN.get(t,t),expr)); i=e
            elif re.match(r'\s*(?:[-+|&^*/]=|\+\+|--|\[|\.)',body[k:]): ok=False; break
            else:
                out.append(body[i:u.start()]+'((%s)%s(%s))'%(t,fn[t],a)); i=k
        if not ok or not uses: continue
        out.append(body[i:])
        if re.search(r'\b%s\b'%var,''.join(out)): continue
        decl='' if not capture else '%sconst gaddr %s = %s;%s'%(m[1] or '',capture,arg,'\n' if m[5] else ' ')
        s=s[:m.start()]+decl+''.join(out)+s[end:]; n+=1; pos=m.start()
    if n:
        if '"game/stream.h"' not in s:
            s=s.replace('#include "game/game_image.h"','#include "game/game_image.h"\n#include "game/stream.h"',1) if '#include "game/game_image.h"' in s else s.replace('#include','#include "game/stream.h"\n#include',1)
        open(path,'w').write(s); print(path,n); total+=n
print('total',total)
