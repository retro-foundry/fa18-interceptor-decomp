"""Add bounded scratch-prefix notifications to a diagnostic canvas copy."""
from pathlib import Path
import argparse


def instrument(source: str) -> str:
    """The recording owner supplies model_private_prefix_mark(part, bytes)."""
    source = 'void model_private_prefix_mark(unsigned,unsigned);\n' + source

    def patch(before: str, after: str) -> None:
        nonlocal source
        if source.count(before) != 1:
            raise ValueError(f'Expected one canvas marker: {before!r}')
        source = source.replace(before, after)

    patch(
        '    }\n#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)\n    CanvasGeometry *geometry=NULL;',
        '    }\n    model_private_prefix_mark(0,count*sizeof s->input[0]);\n#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)\n    CanvasGeometry *geometry=NULL;',
    )
    patch('    if(size<3) {',
          '    model_private_prefix_mark(1,size*sizeof s->clipped[0]);\n    if(size<3) {')
    patch('    ++w->polygons;\n    const int result=fill(',
          '    model_private_prefix_mark(2,size*sizeof s->screen[0]);\n    ++w->polygons;\n    const int result=fill(')
    patch('    ++active->polygons;',
          '    model_private_prefix_mark(2,count*sizeof active->scratch.screen[0]);\n    ++active->polygons;')
    patch(
        '    geometry_copy(s->edges,geometry->edges,geometry->edge_count*sizeof s->edges[0]);',
        '    geometry_copy(s->edges,geometry->edges,geometry->edge_count*sizeof s->edges[0]);\n    model_private_prefix_mark(1,geometry->clipped_count*sizeof s->clipped[0]);\n    model_private_prefix_mark(2,geometry->clipped_count*sizeof s->screen[0]);\n    model_private_prefix_mark(4,geometry->edge_count*sizeof s->edges[0]);',
    )
    patch('    /* Three scratch words per row fit the compact RTG canvas. Larger or',
          '    model_private_prefix_mark(4,edge_count*sizeof s->edges[0]);\n    /* Three scratch words per row fit the compact RTG canvas. Larger or')
    patch(
        'static int paired_rows(NativeCanvasScratch *s,unsigned edge_count,int first_y,int last_y) {',
        'static int paired_rows(NativeCanvasScratch *s,unsigned edge_count,int first_y,int last_y) {\n    model_private_prefix_mark(3,(unsigned)(3*(last_y+1))*sizeof s->intersections[0]);',
    )
    patch(
        '    for(int y=first_y;y<=last_y;++y) {\n        if(!(y&15)) native_cooperative_poll();\n        int32_t *intersections=',
        '    if(!paired)model_private_prefix_mark(3,edge_count*sizeof s->intersections[0]);\n    for(int y=first_y;y<=last_y;++y) {\n        if(!(y&15)) native_cooperative_poll();\n        int32_t *intersections=',
    )
    return source


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    if args.input.resolve() == args.output.resolve():
        parser.error('Use a separate diagnostic output file')
    args.output.write_text(instrument(args.input.read_text()), newline='\n')
