"""Create separately compiled live-cache canvas/primitive diagnostic copies."""
from pathlib import Path
import importlib.util


def inline_storage_accessors(source: str) -> str:
    """Keep captured scalar accesses in callers, including their touch checks."""
    for result, name in [
        ('uint16_t', 'native_storage_load16'),
        ('uint32_t', 'native_storage_load32'),
        ('void', 'native_storage_store16'),
        ('void', 'native_storage_store32'),
    ]:
        declaration = f'static inline {result} {name}('
        assert source.count(declaration) == 2, name  # Packed and portable views.
        source = source.replace(declaration,
            f'static inline __attribute__((always_inline)) {result} {name}(')
    return source


def indexed_word_accessors(source: str) -> str:
    """Use ordinary words for the recorder's disjoint indexed output owners."""
    load = 'return native_storage_load32(p);'
    assert source.count(load) == 1
    source = source.replace(load, 'return model_capture_raw_load32(p);')
    stores = [f'native_storage_store32(p,{value});' for value in ('value', 'word')]
    assert sum(source.count(store) for store in stores) == 1
    for store in stores:
        source = source.replace(store, store.replace('native_storage_', 'model_capture_raw_'))
    return source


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
    prototype = 'void model_private_prefix_mark(unsigned,unsigned);'
    assert source.count(prototype) == 1
    end = source.index(prototype) + len(prototype)
    source = source[:end] + source[end:].replace(
        'model_private_prefix_mark(',
        'if(model_private_prefix_active)model_private_prefix_mark(')
    for name in ['mc_pixel', 'mc_line_pixel', 'mc_span']:
        source = source.replace(name+'(', 'if(model_capture_active)'+name+'(')
    return 'extern unsigned model_capture_active,model_private_prefix_active;\n'+source


def span_header(source: str) -> str:
    source = indexed_word_accessors(source)
    for declaration, call in [
        ('static void native_canvas_fill_span(uint8_t *p,unsigned count,uint32_t ink) {',
         'mc_span(p,count,0,native_canvas_byte_lanes(ink&255u),0);'),
        ('static void native_canvas_map_span(uint8_t *p,unsigned count,uint32_t keep,uint32_t flip,int cross) {',
         'mc_span(p,count,keep,flip,cross);'),
    ]:
        assert source.count(declaration) == 1
        source = source.replace(declaration, declaration+'\n if(model_capture_active)'+call)
    return 'extern unsigned model_capture_active;\n#include "cache.h"\n'+source
