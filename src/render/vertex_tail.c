#include "render/vertex_tail.h"

#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

/* A vertex: three coordinate words, wrapping as the 68000 word arithmetic
 * does. */
typedef struct {
    int16_t x, y, z;
} Vertex;

static Vertex get(gaddr w, int offset) {
    Vertex v;
    v.x = (*(GameWord *)(GAME_PTR(uint8_t, w) + ((int32_t)offset)));
    v.y = (*(GameWord *)(GAME_PTR(uint8_t, w) + ((int32_t)offset + 2)));
    v.z = (*(GameWord *)(GAME_PTR(uint8_t, w) + ((int32_t)offset + 4)));
    return v;
}

static void put(gaddr w, int offset, Vertex v) {
    (*(GameWord *)(GAME_PTR(uint8_t, w) + ((int32_t)offset)) = (int16_t)(v.x));
    (*(GameWord *)(GAME_PTR(uint8_t, w) + ((int32_t)offset + 2)) = (int16_t)(v.y));
    (*(GameWord *)(GAME_PTR(uint8_t, w) + ((int32_t)offset + 4)) = (int16_t)(v.z));
}

static Vertex add(Vertex a, Vertex b) {
    Vertex v = {(int16_t)(a.x + b.x), (int16_t)(a.y + b.y), (int16_t)(a.z + b.z)};
    return v;
}

static Vertex sub(Vertex a, Vertex b) {
    Vertex v = {(int16_t)(a.x - b.x), (int16_t)(a.y - b.y), (int16_t)(a.z - b.z)};
    return v;
}

static Vertex half(Vertex a) {
    Vertex v = {(int16_t)(a.x >> 1), (int16_t)(a.y >> 1), (int16_t)(a.z >> 1)};
    return v;
}

/* (a + b) >> 1, the sum wrapping to a word first. */
static Vertex midpoint(Vertex a, Vertex b) {
    return half(add(a, b));
}

static void translated_tail(gaddr workspace) {
    const Vertex displacement=sub(get(workspace,0x0c),get(workspace,0));
    put(workspace,0x8a,add(get(workspace,6),displacement));
    put(workspace,0x90,add(get(workspace,0x1e),displacement));
}

void derive_shown_translated_vertices(void) {
    /* C0D6C4/C0D6E0: ADDI.W wraps the record offset before ADDA.W. */
    translated_tail(CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record)+0xa4));
    translated_tail(WORKSPACES);
}

void derive_vertex_tail(gaddr w) {
    Vertex p = get(w, 0x12), q = get(w, 0x18), t = get(w, 0x1E);
    Vertex r = get(w, 0x36), s = get(w, 0x30);
    Vertex m = midpoint(p, q), a, b, u, edge, x, l, n;

    put(w, 0x84, m);
    a = sub(m, sub(r, m));          /* 2m - r */
    put(w, 0x8A, a);
    b = add(sub(r, s), a);          /* 2m - s */
    put(w, 0x90, b);
    edge = sub(t, p);
    u = add(q, edge);
    put(w, 0x96, u);
    put(w, 0xE4, add(a, edge));
    put(w, 0xEA, add(b, edge));
    put(w, 0xA8, midpoint(add(b, edge), add(a, edge)));
    x = midpoint(u, t);
    put(w, 0x9C, midpoint(x, t));
    put(w, 0xA2, midpoint(x, u));
    put(w, 0xAE, midpoint(get(w, 0x0C), get(w, 0x06)));

    l = sub(get(w, 0x24), get(w, 0x2A));
    put(w, 0x7E, add(get(w, 0x3C), l));
    put(w, 0xB4, add(get(w, 0x48), l));
    put(w, 0xBA, add(get(w, 0x54), l));
    n = add(l, half(l));
    put(w, 0xC0, add(get(w, 0x06), n));
    put(w, 0xC6, add(get(w, 0x0C), n));
    put(w, 0xD8, add(get(w, 0xC0), l));
    put(w, 0xDE, add(get(w, 0xC6), l));
    n = add(n, l);
    put(w, 0xCC, add(get(w, 0x42), n));
    put(w, 0xD2, add(get(w, 0x4E), n));
}

gaddr derive_shown_vertices(gaddr stream) {
    gaddr shown = CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record) + 0xA4);
    gaddr w = WORKSPACES + (gaddr)(int32_t)((int16_t)GAME_WORD(stream));

    derive_vertex_tail(shown);
    derive_vertex_tail(w);
    put(w, 0x294, midpoint(midpoint(get(w, 0x6C), get(w, 0x72)), get(w, 0x60)));
    return stream + 2;
}

static void parallelogram_vertices(gaddr workspace) {
    static const int starts[]={0,0x12,0x2a,0x3c,0x4e};
    for(unsigned i=0;i<5;++i) {
        int at=starts[i];
        put(workspace,0x60+6*(int)i,
            add(get(workspace,at),sub(get(workspace,at+12),get(workspace,at+6))));
    }
}
void derive_shown_parallelogram_vertices(void) {
    parallelogram_vertices(CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record)+0xa4));
    parallelogram_vertices(WORKSPACES);
}
static void reflected_vertices(gaddr workspace) {
    for(unsigned group=0;group<2;++group) {
        const Vertex origin=get(workspace,group?0x12:0x18);
        for(unsigned i=0;i<4;++i)
            put(workspace,0x5a+24*(int)group+6*(int)i,
                sub(origin,sub(get(workspace,0x2a+24*(int)group+6*(int)i),origin)));
    }
}
void derive_shown_reflected_vertices(void) {
    reflected_vertices(CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record)+0xa4));
    reflected_vertices(WORKSPACES);
}
static void midpoint_vertices(gaddr workspace) {
    Vertex p=get(workspace,0),q=add(get(workspace,6),sub(get(workspace,12),p));
    put(workspace,0x8a,q);
    q=midpoint(q,p);put(workspace,0x90,q);
    Vertex displacement=half(sub(q,p));
    p=sub(p,displacement);put(workspace,0x96,p);
    Vertex r=get(workspace,6),halfway=half(sub(q,r));
    r=sub(r,halfway);put(workspace,0xa2,r);
    put(workspace,0xa8,sub(r,displacement));
    put(workspace,0x9c,sub(get(workspace,0x96),halfway));
}
void derive_shown_midpoint_vertices(void) {
    midpoint_vertices(CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record)+0xa4));
    midpoint_vertices(WORKSPACES);
}
void derive_workspace_extensions(void) {
    const gaddr w=WORKSPACES;
    Vertex p=get(w,0),q=get(w,6),r=get(w,12);
    p=add(p,sub(q,r));put(w,0x42,p);
    p=add(p,sub(r,get(w,0x18)));put(w,0x48,p);
    p=get(w,0);q=get(w,6);
    put(w,0x4e,sub(p,sub(get(w,0x12),q)));
    Vertex displacement=sub(get(w,0x24),q);
    put(w,0x54,add(p,displacement));
    put(w,0x5a,add(get(w,0x0c),displacement));
    put(w,0x60,add(get(w,0x42),displacement));
    displacement=sub(get(w,0x36),get(w,0x18));
    put(w,0x66,add(get(w,0x12),displacement));
    put(w,0x6c,add(get(w,0x48),displacement));
    put(w,0x72,add(get(w,0x4e),displacement));
    p=get(w,0x1e);displacement=sub(get(w,0x2a),p);
    put(w,0x78,sub(sub(p,displacement),displacement));
}
void derive_workspace_midpoint_extensions(void) {
    const gaddr w=WORKSPACES;
    Vertex mid=half(add(get(w,6),get(w,12)));
    Vertex reflection=sub(mid,sub(get(w,0x12),mid));
    put(w,0x1e,mid);put(w,0x24,reflection);
    put(w,0x2a,add(mid,half(half(sub(get(w,0),mid)))));
    Vertex displacement=sub(get(w,0x18),reflection);
    put(w,0x30,add(get(w,6),displacement));
    put(w,0x36,add(get(w,12),displacement));
    put(w,0x3c,add(get(w,0x12),displacement));
    Vertex p=get(w,0x2a);displacement=sub(get(w,0),p);
    put(w,0x42,sub(sub(p,displacement),displacement));
}
gaddr derive_edge_vertices(gaddr stream) {
    int16_t a = ((int16_t)stream_word(stream)), b = ((int16_t)stream_word((stream) + 2u)), w = ((int16_t)stream_word((stream) + 4u));
    gaddr bank = WORKSPACES;
    gaddr target = WORKSPACES + (gaddr)(int32_t)w;
    Vertex edge = sub(get(bank + (gaddr)(int32_t)b, 0), get(bank + (gaddr)(int32_t)a, 0));
    int steps;

    put(target, 0x12, add(get(target, 0x00), edge));
    edge = half(edge);
    put(target, 0x18, add(get(target, 0x06), edge));
    put(target, 0x1E, add(get(target, 0x0C), edge));
    steps = (int8_t)(CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.script_record))->f7C & 0x7F) >> 4;
    return stream + 6 + (gaddr)(14 * steps);
}
static Vertex quarter(Vertex a) {
    Vertex v={(int16_t)(a.x>>2),(int16_t)(a.y>>2),(int16_t)(a.z>>2)};return v;
}
static void compact_tail(gaddr w) {
    Vertex p=get(w,0x12),q=get(w,0x18),edge=sub(get(w,0x1e),p);
    put(w,0x54,add(q,edge));
    put(w,0x5a,add(q,sub(p,get(w,0x2a))));
    put(w,0x3c,sub(q,sub(get(w,0x24),p)));
    Vertex upper=add(midpoint(p,q),quarter(edge));
    put(w,0x42,upper);put(w,0x48,midpoint(upper,get(w,0)));
    Vertex split=quarter(sub(get(w,0x36),get(w,0x2a)));
    put(w,0x4e,add(add(get(w,0x2a),split),half(split)));
}
gaddr derive_compact_shown_vertices(gaddr stream) {
    compact_tail(CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record)+0xa4));
    compact_tail(WORKSPACES+(gaddr)(int32_t)((int16_t)GAME_WORD(stream)));return stream+2;
}
static void extended_tail(gaddr w) {
    Vertex p=get(w,0x12),q=get(w,0x18),edge=sub(get(w,0x1e),p);
    put(w,0x96,add(q,edge));
    Vertex base=add(q,sub(p,get(w,0x30)));
    put(w,0x66,base);put(w,0x8a,add(base,edge));
    Vertex across=sub(get(w,0x24),get(w,6));
    put(w,0xa2,add(get(w,0x24),across));
    Vertex moved=add(get(w,0xc),across);
    put(w,0x6c,moved);put(w,0xa8,add(moved,across));
    put(w,0x9c,add(get(w,0x36),across));
    Vertex half_edge=half(across);
    put(w,0x72,add(get(w,0x2a),half_edge));put(w,0x78,add(get(w,0x60),half_edge));
    Vertex wing=add(midpoint(p,q),add(add(across,across),half_edge));
    put(w,0x7e,wing);put(w,0x84,midpoint(wing,get(w,0)));
    put(w,0xae,add(get(w,0),half_edge));put(w,0x90,midpoint(get(w,0x30),get(w,0x42)));
}
gaddr derive_extended_shown_vertices(gaddr stream) {
    extended_tail(CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record)+0xa4));
    gaddr w=WORKSPACES+(gaddr)(int32_t)((int16_t)GAME_WORD(stream));extended_tail(w);
    put(w,0x258,midpoint(midpoint(get(w,0x4e),get(w,0x54)),get(w,0x3c)));
    return stream+2;
}
