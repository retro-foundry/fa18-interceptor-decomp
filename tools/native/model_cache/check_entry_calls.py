"""Exercise exported calls, local shadows and callback identities in real C."""
from pathlib import Path
import argparse
from datetime import datetime, timezone
import hashlib
import importlib.util
import json
import subprocess


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clang',default='clang')
    parser.add_argument('--output',type=Path)
    args=parser.parse_args()
    root=Path(__file__).resolve().parents[3]
    out=(args.output or root/'build/amiga-hardware-performance'/('entry-call-check-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%f'))).resolve()
    if not out.is_relative_to(root/'build'):
        parser.error('generated fixtures must remain inside this repository build directory')
    out.mkdir(parents=True)
    spec=importlib.util.spec_from_file_location('entry_capture',Path(__file__).with_name('entry_capture.py'))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    (out/'game').mkdir()
    header='''#ifndef ENTRY_TEST_ACCESS_H
#define ENTRY_TEST_ACCESS_H
extern unsigned model_capture_active,recorded_reads;
static inline unsigned native_data_read8(unsigned x){if(model_capture_active)++recorded_reads;return x;}
static inline unsigned mc_plain_read8(unsigned x){return x;}
#endif
'''
    (out/'game/capture_plain.h').write_text(header,newline='\n')
    sources={
        'a':'''#include "game/capture_plain.h"
int provider(unsigned x){return native_data_read8(x)+10;}
int (*callback)(unsigned)=provider;
int identity(void){return callback==provider;}
int direct(unsigned x){(void)native_data_read8(x);return provider(x);}
int shadow(int (*provider)(unsigned),unsigned x){(void)native_data_read8(x);return provider(x);}
''',
        'b':'''#include "game/capture_plain.h"
static int provider(unsigned x){return native_data_read8(x)+100;}
int local(unsigned x){(void)native_data_read8(x);return provider(x);}
''',
        'c':'''#include "game/capture_plain.h"
int provider(unsigned);
int cross(unsigned x){(void)native_data_read8(x);return provider(x);}
''',
    }
    runtime='''#include <stdio.h>
unsigned model_capture_active,recorded_reads;
int provider(unsigned),direct(unsigned),local(unsigned),cross(unsigned),identity(void);
int mc_plain_fn_provider(unsigned),mc_plain_fn_cross(unsigned);
int shadow(int (*)(unsigned),unsigned);
extern int (*callback)(unsigned);
static int other(unsigned x){return (int)x+1000;}
int main(void){
 for(model_capture_active=0;model_capture_active<2;++model_capture_active){
  recorded_reads=0;
  if(!model_capture_active && (mc_plain_fn_provider(3)!=13 || mc_plain_fn_cross(3)!=13))return 24;
  if(provider(3)!=13 || direct(3)!=13 || cross(3)!=13 || local(3)!=103)return 21;
  if(shadow(other,3)!=1003){puts("shadow function pointer misrouted");return 20;}
  if(!identity() || callback!=provider || callback(3)!=13)return 22;
  if((recorded_reads!=0)!=(model_capture_active!=0))return 23;
 }
 puts("entry calls: external direct calls, static names, shadow function pointers, callback identities and recorded/ordinary paths passed");return 0;
}
'''
    def run(command,log,expected=0):
        result=subprocess.run(command,capture_output=True,text=True)
        (out/log).write_text(result.stdout+result.stderr)
        if result.returncode!=expected:raise RuntimeError((log,result.returncode,result.stdout,result.stderr))
        return result
    generated={};reports={}
    for name,text in sources.items():
        original=out/(name+'.c');original.write_text(text,newline='\n')
        ast=run([args.clang,'-std=c11','-I'+str(out),'-fsyntax-only','-Xclang','-ast-dump=json',str(original)],name+'-ast.log')
        (out/(name+'-ast.json')).write_text(ast.stdout)
        body,report=module.transform_source(original.read_bytes(),json.loads(ast.stdout),ordinary_exports=frozenset(['provider','direct','shadow','local','cross']))
        target=out/(name+'-generated.c');target.write_bytes(body);generated[name]=target;reports[name]=report
    main_source=out/'main.c';main_source.write_text(runtime,newline='\n')
    ordinary=out/'ordinary.exe';run([args.clang,'-std=c11','-O2','-I'+str(out),*[str(p) for p in generated.values()],str(main_source),'-o',str(ordinary)],'compile.log')
    result=run([str(ordinary)],'ordinary.log');print(result.stdout.strip())
    bad=out/'a-corrupt.c';body=generated['a'].read_text()
    start=body.index('mc_plain_fn_shadow(')
    at=body.index('return provider(x);',start)
    bad.write_text(body[:at]+body[at:].replace('return provider(x);','return mc_plain_fn_provider(x);',1),newline='\n')
    negative=out/'corrupt.exe';run([args.clang,'-std=c11','-O2','-I'+str(out),str(bad),str(generated['b']),str(generated['c']),str(main_source),'-o',str(negative)],'bad-compile.log')
    rejected=run([str(negative)],'bad.log',20);assert 'shadow function pointer misrouted' in rejected.stdout
    (out/'identity.json').write_text(json.dumps({'module_sha256':hashlib.sha256(Path(__file__).with_name('entry_capture.py').read_bytes()).hexdigest(),'reports':reports,'scope':'Standalone compiled C call-routing test. Its access fixture records selection only; it supplies no game behavior or performance evidence. Deliberate indirect-to-direct corruption must fail.'},indent=2)+'\n')
    print('Deliberate indirect-call corruption rejected')


if __name__=='__main__':
    main()
