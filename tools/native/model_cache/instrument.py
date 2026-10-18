"""Create separately compiled live-cache canvas/primitive diagnostic copies."""
from pathlib import Path
import importlib.util


def canvas(source: str) -> str:
    path = Path(__file__).parents[1] / 'private_scratch_prefix/instrument_canvas.py'
    spec = importlib.util.spec_from_file_location('private_prefix', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    source = module.instrument(source)

    def replace(old, new, count=1):
        nonlocal source
        assert source.count(old) == count, old
        source = source.replace(old, new)

    source = '#include "cache.h"\n' + source
    replace('} else pixels[at]=colours[pixels[at]&15u];',
            '} else {mc_pixel(pixels+at,colours);pixels[at]=colours[pixels[at]&15u];}')
    replace('        *p=solid?ink:colours[*p&15u];',
            '        mc_line_pixel(p,solid,ink,colours);*p=solid?ink:colours[*p&15u];')
    replace('                    pixels[at]=colours[pixels[at]&15u];',
            '                    mc_pixel(pixels+at,colours);pixels[at]=colours[pixels[at]&15u];')
    # OR 2 preserves *all* other bits, including the high nibble.
    replace('static inline __attribute__((always_inline)) void set_material_bit_span(uint8_t *p,unsigned count) {',
            'static inline __attribute__((always_inline)) void set_material_bit_span(uint8_t *p,unsigned count) {\n mc_span(p,count,0xfdu,2,0);')
    return source


def span_header(source: str) -> str:
    for declaration, call in [
        ('static void native_canvas_fill_span(uint8_t *p,unsigned count,uint32_t ink) {',
         'mc_span(p,count,0,native_canvas_byte_lanes(ink&255u),0);'),
        ('static void native_canvas_map_span(uint8_t *p,unsigned count,uint32_t keep,uint32_t flip,int cross) {',
         'mc_span(p,count,keep,flip,cross);'),
    ]:
        assert source.count(declaration) == 1
        source = source.replace(declaration, declaration+'\n '+call)
    return '#include "cache.h"\n'+source
