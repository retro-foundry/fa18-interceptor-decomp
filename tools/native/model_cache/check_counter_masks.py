"""Check the actual cache mask body against an independent byte oracle."""
from pathlib import Path
import argparse
import os
import subprocess


def main():
    root = Path(__file__).resolve().parents[3]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc', default='clang')
    parser.add_argument('--output', type=Path,
                        default=root/'build/model-counter-mask-test')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    text = Path(__file__).with_name('cache.c').read_text()
    begin = text.index('static uint32_t mask_for(')
    end = text.index('static int audio_word(', begin)
    body = text[begin:end]
    source = '''#include <stdint.h>
#include <stdio.h>
#include "game/globals.h"
static struct {unsigned frame;} context,*current=&context;
''' + body + '''
static uint32_t oracle(unsigned at,unsigned frame){
    const unsigned bytes[6]={0x80000u+frame-0x34u,0x80000u+frame-0x33u,
      0x80000u+frame-0x32u,0x80000u+frame-0x31u,LIST_COUNT-0xc00000u,LIST_COUNT-0xc00000u+1};
    uint32_t answer=0;
    for(unsigned b=0;b<4;++b){unsigned retained=1;for(unsigned n=0;n<6;++n)if(at+b==bytes[n])retained=0;if(retained)answer|=(uint32_t)255u<<(24-8*b);}
    return answer;
}
int main(void){
    unsigned count=0;
    for(unsigned frame=0x34;frame<=0x80000u;++frame){context.frame=frame;unsigned first=(0x80000u+frame-0x34u)&~3u;unsigned list=(LIST_COUNT-0xc00000u)&~3u;
        unsigned words[10]={first-4,first,first+4,first+8,list-4,list,list+4,0,0x7fffc,0xffffc};
        for(unsigned n=0;n<10;++n){uint32_t actual=mask_for(words[n]),expected=oracle(words[n],frame);if(actual!=expected){printf("mask mismatch frame=%x word=%x actual=%x expected=%x\\n",frame,words[n],actual,expected);return 20;}++count;}
    }
    printf("actual optimized mask passed independent byte exclusion oracle: %u cases\\n",count);return 0;
}
'''
    test = args.output/'test.c'
    test.write_text(source, newline='\n')
    program = args.output/('test.exe' if os.name == 'nt' else 'test')
    subprocess.run([args.cc, '-std=c11', '-O3', '-I'+str(root/'src'),
                    str(test), '-o', str(program)], check=True)
    subprocess.run([str(program)], check=True)


if __name__ == '__main__':
    main()
