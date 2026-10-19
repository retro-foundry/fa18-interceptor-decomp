#!/usr/bin/env python3
"""Rewrite constant-offset rd_/wr_ accesses into typed record accessors.

  recfix.py scan     SRC          clusters of (file, function, base) with their offsets
  recfix.py scanall  SRC          the same, including offset-0 uses
  recfix.py layout   RULES SRC    the struct text each rule set would generate
  recfix.py genheaders RULES SRC [--dry]   write the layout headers
  recfix.py apply    RULES SRC [--dry]     rewrite the sources

RULES is a directory (several, joined with ':') holding types*.json and *.rules,
or one JSON file. A rule says "every constant-offset access through this base is
a field of this type". A base is a variable, a member path (w.record), a call
(voice(3)), *p, p++ or a global name; an optional runtime offset (a + 4*i) is
kept verbatim and goes through GAME_GET_OFF. The *.rules lines are

  @file render/model.c          the rules that follow are for this file
  var var2 = Type               every function in the file
  func.var = Type               one function ('-' as the type leaves it raw)
  :w.record = Type              file-wide, for a base with a '.' or '->'
  func:w.record = Type          one function, for such a base
  @global NAME = Type           a fixed-address macro, in every file

The generated headers are written under SRC. RECFIX_EXTRA (':'-separated
directories relative to SRC, e.g. ../tools) adds more sources, and
RECFIX_LAYOUT_CACHE keeps a layout, and every field's member type, fixed across
the rounds of one run (an accessor without an explicit type means "the declared
type", so that must never change between rounds).
"""
import json, os, re, sys, collections

CALL = re.compile(r'\b(rd|wr)_(u8|s8|u16|s16|u32|s32)\s*\(')
WIDTH = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4}
NUM = r'(?:0x[0-9A-Fa-f]+|\d+)[uU]?'
# [(gaddr)] ( [(gaddr)] IDENT ) [+ NUM]   -- optional cast/parens around the base
PATH = r'[A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*|\[[^\[\]]*\])*'
BASE = re.compile(r'^\s*(?:\(\s*gaddr\s*\)\s*)?\(?\s*(?:\(\s*gaddr\s*\)\s*)?(' + PATH + r')\s*\)?\s*'
                  r'(?:([+-])\s*(' + NUM + r'|[A-Za-z_]\w*)\s*)?$')
CONSTS = {}
FILE_CONSTS = {}
CUR = [None]
BEYOND = []
DEF = re.compile(r'^[ \t]*#define[ \t]+([A-Za-z_]\w*)[ \t]+\(?(0x[0-9A-Fa-f]+|\d+)[uU]?\)?[ \t]*(?:/\*.*)?$', re.M)
ENUM_BLOCK = re.compile(r'\benum\b[^{;()]*\{([^}]*)\}')
ENUM_MEMBER = re.compile(r'(?:^|,)\s*(?:/\*.*?\*/\s*)*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+|\d+)[uU]?\s*(?=,|$|/\*|//)', re.S)


def enum_members(text):
    """NAME -> value for members of real enum blocks only (never local variables)"""
    out = []
    for blk in ENUM_BLOCK.finditer(text):
        body = re.sub(r'//[^\n]*', '', blk.group(1))
        for m in ENUM_MEMBER.finditer(body):
            out.append((m.group(1), int(m.group(2), 0)))
    return out


EXPRDEF = re.compile(r'^[ \t]*#define[ \t]+([A-Z][A-Z0-9_]*)[ \t]+(\(?[A-Z0-9_x+\-() \t]+\)?)[ \t]*(?:/\*.*|//.*)?$', re.M)


def eval_expr(expr, table):
    """evaluate NAME/number +,- expressions against table; None if unknown"""
    toks = re.findall(r'0x[0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*|[A-Z][A-Z0-9_]*|[()+\-]', expr)
    if ''.join(toks).replace(' ', '') != re.sub(r'\s+', '', expr):
        return None
    out = []
    for t in toks:
        if t in '()+-':
            out.append(t)
        elif t[0].isdigit():
            out.append(str(int(re.sub(r'[uUlL]+$', '', t), 0)))
        elif t in table:
            out.append(str(table[t]))
        else:
            return None
    try:
        return int(eval(''.join(out), {'__builtins__': {}}))
    except Exception:
        return None


def harvest(src):
    glob = {}
    amb = set()
    for rel, p in source_files(src):
        t = open(p).read()
        local = {}
        pairs = [(m.group(1), int(m.group(2), 0)) for m in DEF.finditer(t)] + enum_members(t)
        for n, v in pairs:
            local[n] = v
            if rel.startswith('..'):
                continue                     # tool programs: their own constants only
            if n in glob and glob[n] != v:
                amb.add(n)
            glob.setdefault(n, v)
        FILE_CONSTS[rel] = local
        local['__exprs__'] = {m.group(1): m.group(2) for m in EXPRDEF.finditer(t)}
    for a in amb:
        glob.pop(a, None)
    # alias and a+b macros, resolved against the file's own table first
    for _ in range(4):
        for rel, loc in FILE_CONSTS.items():
            for n, e in loc['__exprs__'].items():
                if n in loc:
                    continue
                v = eval_expr(e, {**glob, **{k: x for k, x in loc.items() if k != '__exprs__'}})
                if v is not None:
                    loc[n] = v
                    if n in glob and glob[n] != v:
                        amb.add(n)
                    glob.setdefault(n, v)
        for a in amb:
            glob.pop(a, None)
    for loc in FILE_CONSTS.values():
        loc.pop('__exprs__', None)
    CONSTS.update(glob)

FUNC = re.compile(r'^(?!\s)(?:static\s+|inline\s+|extern\s+)*[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\(')


def split_args(s, start):
    """s[start] is just after '('; return (args list of (a,b) spans, end index of ')')"""
    depth, i, args, a = 1, start, [], start
    while i < len(s):
        c = s[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                args.append((a, i))
                return args, i
        elif c == ',' and depth == 1:
            args.append((a, i))
            a = i + 1
        elif c == '"' or c == "'":
            q = c
            i += 1
            while s[i] != q:
                i += 2 if s[i] == '\\' else 1
        elif s.startswith('/*', i):
            i = s.index('*/', i) + 1
        elif s.startswith('//', i):
            i = s.index('\n', i)
        i += 1
    return None, None


def functions(text):
    """list of (offset, name) for col-0 function-looking lines"""
    out, off = [], 0
    for line in text.split('\n'):
        if line and not line[0].isspace() and not line.startswith(('#', '/', '*', '}', 'typedef', 'enum', 'struct', 'union')):
            m = FUNC.match(line)
            if m and m.group(1) not in ('if', 'while', 'for', 'switch', 'return'):
                out.append((off, m.group(1)))
        off += len(line) + 1
    return out


LOW = set('<>=&|^?:,')   # operators that bind looser than + and -
CALLTERM = re.compile(r'^' + PATH + r'\s*\(')
PREFIX = re.compile(r'^(\+\+|--)\s*(' + PATH + r')$')
POSTFIX = re.compile(r'^(' + PATH + r')\s*(\+\+|--)$')


def split_terms(s):
    """top-level +/- split -> [(sign, term)]; None if a looser operator is at the top level"""
    out, d, cur, sign, i = [], 0, '', 1, 0
    while i < len(s):
        c = s[i]
        if c in '([':
            d += 1
        elif c in ')]':
            d -= 1
        if d == 0 and c in LOW and not (c == '>' and i and s[i - 1] == '-'):
            return None
        if d == 0 and (s.startswith('++', i) or s.startswith('--', i)):
            return None           # a side effect: never split or reinterpret it
        if d == 0 and c in '+-' and not (c == '-' and s.startswith('->', i)) and cur.strip():
            out.append((sign, cur.strip()))
            sign = 1 if c == '+' else -1
            cur = ''
        elif d == 0 and c in '+-' and not cur.strip():
            sign = sign * (1 if c == '+' else -1)
        else:
            cur += c
        i += 1
    if cur.strip():
        out.append((sign, cur.strip()))
    return out


def const_term(t, rel):
    t = strip_outer(re.sub(r'\(\s*(gaddr|uint32_t|int32_t|unsigned)\s*\)', '', t).strip())
    if re.fullmatch(NUM, t):
        return int(re.sub(r'[uUlL]+$', '', t), 0)
    if re.fullmatch(r'[A-Z][A-Z0-9_]*', t):
        v = FILE_CONSTS.get(rel, {}).get(t)
        return v if v is not None else CONSTS.get(t)
    return None


def strip_outer(s):
    s = s.strip()
    while s.startswith('(') and s.endswith(')'):
        d = 0
        for i, c in enumerate(s):
            d += c == '('
            d -= c == ')'
            if d == 0 and i < len(s) - 1:
                return s
        s = s[1:-1].strip()
    return s


def base_term(t):
    """is t usable as the base of a record access?  (path, call, *path, path++)"""
    t = t.strip()
    if re.fullmatch(PATH, t) or POSTFIX.match(t) or PREFIX.match(t):
        return True
    if re.fullmatch(r'\*\s*' + PATH, t):
        return True
    if CALLTERM.match(t) and t.endswith(')'):
        d, opened = 0, False
        for i, c in enumerate(t):
            d += c == '('
            d -= c == ')'
            opened = opened or c == '('
            if opened and d == 0 and i < len(t) - 1:
                return False
        return True
    return False


def parse_arg0(a0, rel):
    """-> (base_key, base_text, const_off, has_const, tail_text) or None"""
    s = strip_outer(re.sub(r'^\s*\(\s*gaddr\s*\)\s*', '', a0, count=1))
    if POSTFIX.match(s) or PREFIX.match(s):
        return re.sub(r'\s+', '', s), s, 0, False, None
    terms = split_terms(s)
    if not terms or terms[0][0] < 0 or not base_term(terms[0][1]):
        return None
    base = terms[0][1]
    # constant terms directly after the base, then an optional runtime tail
    off, has, i = 0, False, 1
    while i < len(terms):
        v = const_term(terms[i][1], rel)
        if v is None:
            break
        off += terms[i][0] * v
        has = True
        i += 1
    tail = None
    if i < len(terms):
        parts = []
        for k, (sg, t) in enumerate(terms[i:]):
            parts.append((t if sg > 0 else f"-({t})") if k == 0 else ((' + ' if sg > 0 else ' - ') + t))
        tail = ''.join(parts)
    return re.sub(r'\s+', '', base), base, off, has, tail


def sites(text, rel=None):
    if rel is not None:
        CUR[0] = rel
    """yield dict(kind,typ,start,end,args,base,base_text,off,has_off,tail,func)"""
    funcs = functions(text)
    fi = 0
    for m in CALL.finditer(text):
        args, end = split_args(text, m.end())
        if args is None:
            continue
        while fi + 1 < len(funcs) and funcs[fi + 1][0] <= m.start():
            fi += 1
        fn = funcs[fi][1] if funcs and funcs[fi][0] <= m.start() else None
        a0 = text[args[0][0]:args[0][1]]
        r = parse_arg0(a0, CUR[0])
        if not r:
            continue
        key, btext, off, has, tail = r
        yield dict(kind=m.group(1), typ=m.group(2), start=m.start(), end=end + 1,
                   args=[text[x:y] for x, y in args], base=key, base_text=btext, off=off,
                   has_off=has, tail=tail, func=fn)


def source_files(src, extra=True):
    """every .c/.h under SRC (and RECFIX_EXTRA roots), in sorted path order: what the
    generators decide must not depend on the order a filesystem lists directories"""
    roots = [src]
    if extra:
        roots += [os.path.join(src, r) for r in filter(None, os.environ.get('RECFIX_EXTRA', '').split(':'))]
    for root in roots:
        for d, dirs, fs in os.walk(root):
            dirs.sort()
            if 'fixtures' in d.split(os.sep) and root is not src:
                continue
            for f in sorted(fs):
                if f.endswith('.c') or f.endswith('.h'):
                    p = os.path.join(d, f)
                    yield os.path.relpath(p, src), p


def in_type(rules, r, off, width):
    return True


def element_split(rules, t, off, tail):
    """past the end of a sized record = a field of a later element: (field offset, tail)"""
    size = rules['types'].get(t, {}).get('size')
    if size and off >= size:
        r = off % size
        extra = off - r
        return r, (f"{extra}" if tail is None else f"{extra} + {tail}")
    return off, tail


def match_rule(rules, rel, func, base):
    best = None
    for r in rules:
        if r['file'] not in (rel, '*') or r['var'] != base:
            continue
        if r.get('func') not in (None, func):
            continue
        score = (r['file'] == rel) * 2 + (r.get('func') is not None)
        if best is None or score > best[0]:
            best = (score, r)
    if best and best[1]['type'] == '-':
        return None
    return best[1] if best else None


def cmd_scanall(src):
    """like scan, but also the bare (offset 0) uses; full offset lists"""
    harvest(src)
    for rel, p in source_files(src):
        text = open(p).read()
        cl = collections.defaultdict(list)
        for s in sites(text, rel):
            cl[(s['func'], s['base'])].append((s['off'], s['typ'], s['kind']))
        for (fn, base), v in sorted(cl.items(), key=lambda x: str(x)):
            offs = ' '.join(f"{o:x}{t[0]}{WIDTH[t]*8}{k[0]}" for o, t, k in v)
            print(f"{rel}\t{fn}\t{base}\t{len(v)}\t{offs}")


def cmd_scan(src):
    harvest(src)
    for rel, p in source_files(src):
        text = open(p).read()
        cl = collections.defaultdict(list)
        for s in sites(text, rel):
            if s['has_off']:
                cl[(s['func'], s['base'])].append((s['off'], s['typ'], s['kind']))
        for (fn, base), v in sorted(cl.items(), key=lambda x: str(x)):
            offs = ' '.join(f"{o:x}{t[0]}{WIDTH[t]*8}{k[0]}" for o, t, k in v[:14])
            print(f"{rel}\t{fn}\t{base}\t{len(v)}\t{offs}")


CT = {'u8': 'uint8_t', 's8': 'int8_t', 'u16': 'uint16_t', 's16': 'int16_t',
      'u32': 'uint32_t', 's32': 'int32_t'}


def layout(rules, src):
    """type -> {(off,width): Counter(of typ)}"""
    acc = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
    for rel, p in source_files(src):
        text = open(p).read()
        for s in sites(text, rel):
            r = match_rule(rules['rules'], rel, s['func'], s['base'])
            if r:
                o2, _ = element_split(rules, r['type'], s['off'], s['tail'])
                acc[r['type']][(o2, WIDTH[s['typ']])][s['typ']] += 1
    # accumulate across rounds: fields seen by earlier rounds stay in the layout, and
    # every field's member type is fixed the first time it is decided (an accessor
    # without an explicit type means "the declared type", so that must never change)
    cache = os.environ.get('RECFIX_LAYOUT_CACHE')
    if cache and os.path.exists(cache):
        saved = json.load(open(cache))
        for t, d in saved['layout'].items():
            for k, c in d.items():
                off, w = k.split('/')
                key = (int(off), int(w))
                if key not in acc[t]:
                    for ty, n in c.items():
                        acc[t][key][ty] += n
        for k, v in saved['frozen'].items():
            t, off, w = k.split('|')
            FROZEN[(t, int(off), int(w))] = v
    for t, d in acc.items():
        for (o, w), c in d.items():
            if (t, o, w) not in FROZEN:
                FROZEN[(t, o, w)] = member_type(rules, t, o, w, c)
    if cache:
        json.dump({'layout': {t: {f"{o}/{w}": dict(c) for (o, w), c in d.items()} for t, d in acc.items()},
                   'frozen': {f"{t}|{o}|{w}": v for (t, o, w), v in FROZEN.items()}}, open(cache, 'w'))
    # fields reached only through loops/computed offsets, declared by hand
    for t, d in rules['types'].items():
        for e in d.get('extra', []):
            k, ty = e.split(':')
            off, w = k.split('/')
            acc[t][(int(off, 0), int(w))][ty] += 1
    return acc


FROZEN = {}   # (type, offset, width) -> member type key; fixed once decided, across rounds


def member_type(rules, t, off, width, counter):
    k = (t, off, width)
    if k in FROZEN:
        return FROZEN[k]
    d = rules['types'].get(t, {}).get('decl', {})
    dk = f"0x{off:02X}/{width}"
    if dk in d:
        r = d[dk]
    else:
        # the most used access type; on a tie, the unsigned one, then by name
        r = max(counter, key=lambda k: (counter[k], k[0] == 'u', k)) if counter else {1: 'u8', 2: 'u16', 4: 'u32'}[width]
    return r


def member_name(rules, t, off, width, multi, fields=None):
    n = rules['types'].get(t, {}).get('names', {})
    k = f"0x{off:02X}/{width}"
    if k in n:
        return n[k]
    plain = f"0x{off:02X}"
    if plain in n:
        if not multi:
            return n[plain]
        # several widths share the offset: the plain name belongs to the one
        # no explicit "/width" key claims, preferring the most-used width
        free = [w for (o, w) in (fields or {}) if o == off and f"0x{off:02X}/{w}" not in n]
        if free:
            best = max(free, key=lambda w: sum((fields[(off, w)]).values()))
            if best == width:
                return n[plain]
    base = f"f{off:02X}" if off >= 0 else f"l{-off:02X}"
    return base + ('' if not multi else {1: 'b', 2: 'w', 4: 'l'}[width])


RD = {'u8': 'u8', 's8': 's8', 'u16': 'u16', 's16': 's16', 'u32': 'u32', 's32': 's32'}
WRN = {'u8': 'u8', 's8': 'u8', 'u16': 'u16', 's16': 's16', 'u32': 'u32', 's32': 's32'}  # no wr_s8


def gen_struct(rules, t, lay):
    """(C text, manual list) for type t: a struct, its layout checks and one
    accessor macro triple per field. Overlapping accesses become named unions
    (widest field | struct of the narrower fields inside it); plain C99."""
    fields = lay.get(t, {})
    declared_size = rules['types'].get(t, {}).get('size')
    widths_at = collections.defaultdict(set)
    for (off, w) in fields:
        widths_at[off].add(w)
    shift = -min([o for (o, _) in fields] + [0])     # base points this far into the struct
    infos = []   # (name, type key, real offset, member path, struct offset)
    manual = []

    def member(soff, w, ind, prefix):
        off = soff - shift
        key = member_type(rules, t, off, w, fields[(off, w)])
        nm = member_name(rules, t, off, w, len(widths_at[off]) > 1, fields)
        infos.append((nm, key, off, prefix + nm, soff))
        doc = rules['types'].get(t, {}).get('field_docs', {}).get(f"0x{off:02X}/{w}")
        if doc:
            doc = doc if len(doc) <= 96 else doc[:95].rstrip() + '...'
            return f"{ind}{CT[key]} {nm}; /* +{off:02X}: {doc} */"
        return f"{ind}{CT[key]} {nm};"

    def layout_range(fs, start, ind, prefix):
        lines, pos, i = [], start, 0
        fs = sorted(fs, key=lambda f: (f[0], -f[1]))
        while i < len(fs):
            off, w = fs[i]
            end = off + w
            group = [fs[i]]
            j = i + 1
            while j < len(fs) and fs[j][0] < end:
                if fs[j][0] + fs[j][1] > end:
                    manual.append((hex(off), hex(fs[j][0])))
                    end = fs[j][0] + fs[j][1]
                group.append(fs[j]); j += 1
            if off > pos:
                lines.append(f"{ind}uint8_t unknown_{pos:02X}[{off-pos}];")
            tag = f" /* +{off:02X} */" if ind == '    ' else ''
            if len(group) == 1:
                line = member(off, w, ind, prefix)
                lines.append(line if '*/' in line else line + tag)
            else:
                first, rest = group[0], group[1:]
                uname = f"u{off:02X}"
                lines.append(f"{ind}union GAME_PACKED {{")
                lines.append(member(first[0], first[1], ind + '    ', prefix + uname + '.'))
                if len(rest) == 1 and rest[0][0] == off:
                    lines.append(member(rest[0][0], rest[0][1], ind + '    ', prefix + uname + '.'))
                else:
                    sname = f"s{off:02X}"
                    inner, _ = layout_range(rest, off, ind + '        ', prefix + uname + '.' + sname + '.')
                    lines.append(f"{ind}    struct GAME_PACKED {{")
                    lines.extend(inner)
                    lines.append(f"{ind}    }} {sname};")
                lines.append(f"{ind}}} {uname};{tag}")
            pos = end
            i = j
        return lines, pos

    lines, pos = layout_range([(o + shift, w) for (o, w) in fields], 0, '    ', '')
    if declared_size and declared_size > pos:
        lines.append(f"    uint8_t unknown_{pos:02X}[{declared_size-pos}];")
        pos = declared_size
    out = [f"typedef struct GAME_PACKED {t} {{"] + lines + [f"}} {t};", f"GAME_RECORD_SIZE({t}, 0x{pos:02X});"]
    if shift:
        out.append(f"/* The base address points 0x{shift:X} bytes into {t}: locals lie below it. */")
    for nm, key, off, path, soff in sorted(infos, key=lambda x: (x[2], x[0])):
        out.append(f"GAME_FIELD_AT({t}, {nm}, {path}, 0x{soff:02X});")
    for nm, key, off, path, soff in sorted(infos, key=lambda x: (x[2], x[0])):
        out.append(f"#define {t}_at_{nm}(b) " + ("((gaddr)(b))" if off == 0 else f"((gaddr)(b) {'-' if off < 0 else '+'} 0x{abs(off):02X}u)"))
        out.append(f"#define {t}_get_{nm}(b) rd_{RD[key]}({t}_at_{nm}(b))")
        out.append(f"#define {t}_set_{nm}(b, ...) wr_{WRN[key]}({t}_at_{nm}(b), __VA_ARGS__)")
    return '\n'.join(out), manual


def cmd_genheaders(rules, src, dry):
    lay = layout(rules, src)
    heads = collections.OrderedDict()
    for t, d in rules['types'].items():
        heads.setdefault(d['header'], []).append(t)
    for h, ts in heads.items():
        guard = 'FA18_' + re.sub(r'[^A-Za-z0-9]', '_', h.upper())
        doc = rules.get('headers', {}).get(h, 'Record layouts (see game/record.h).')
        out = [f"#ifndef {guard}", f"#define {guard}", "", f"/* {doc} */", "",
               '#include "game/record.h"']
        for t in ts:
            if t not in lay:
                print(f"// {t}: no accesses, skipped")
                continue
            text, manual = gen_struct(rules, t, lay)
            if manual:
                print(f"MANUAL {t}: {manual}")
            d = rules['types'][t].get('doc')
            out.append('')
            if d:
                import textwrap
                w = textwrap.wrap(d, 74)
                out.append("/* " + w[0] + (" */" if len(w) == 1 else ""))
                for ln in w[1:-1]:
                    out.append(" * " + ln)
                if len(w) > 1:
                    out.append(" * " + w[-1] + " */")
            out.append(text)
        out += ['', '#endif', '']
        if dry:
            print(f"-- {h}: {len(ts)} types")
        else:
            open(os.path.join(src, h), 'w').write('\n'.join(out))
            print(f"wrote {h} ({len(ts)} types)")


def cmd_layout(rules, src):
    lay = layout(rules, src)
    for b in BEYOND:
        print("// beyond size, left raw:", *b)
    for t in lay:
        print(f"// {t}")
        text, manual = gen_struct(rules, t, lay)
        print(text)
        if manual:
            print("// needs manual union for", [hex(m) for m in manual])
        print()


def top_level_includes(text, limit):
    """end offsets of '#include "..."' lines outside any #if block, before limit"""
    out, depth, pos = [], 0, 0
    for line in text.split('\n'):
        end = pos + len(line)
        if pos >= limit:
            break
        st = line.lstrip()
        if re.match(r'#\s*(if|ifdef|ifndef)\b', st):
            depth += 1
        elif re.match(r'#\s*endif\b', st):
            depth -= 1
        elif depth == 0 and re.match(r'#\s*include\s+"[^"]+"\s*$', st) and end <= limit:
            out.append((pos, end))
        pos = end + 1
    return out


def ensure_includes(text, headers, file_rel=None):
    mm = re.search(r'GAME_(VAR_)?(GET|SET)\w*\(', text)
    first_use = mm.start() if mm else len(text)
    for h in headers:
        if h.startswith('..') and file_rel:
            h = os.path.relpath(os.path.normpath(os.path.join('src', h)), os.path.dirname(os.path.normpath(os.path.join('src', file_rel))))
        inc = f'#include "{h}"'
        if inc in text:
            continue
        ms = top_level_includes(text, first_use)
        if ms:
            at = ms[-1][1]
            text = text[:at] + '\n' + inc + text[at:]
        else:
            first = re.search(r'^#include', text, re.M)
            at = first.start() if first else 0
            text = text[:at] + inc + '\n' + text[at:]
        first_use += len(inc) + 1
    return text


def rewrite_pass(rules, lay, rel, text):
    """one innermost-first pass; returns (new text, edit count)"""
    found = []
    for s in sites(text, rel):
        r = match_rule(rules['rules'], rel, s['func'], s['base'])
        if not r:
            continue
        t, w = r['type'], WIDTH[s['typ']]
        off, tail = element_split(rules, t, s['off'], s['tail'])
        fields = lay[t]
        multi = len({ww for (o, ww) in fields if o == off}) > 1
        f = member_name(rules, t, off, w, multi, fields)
        declared = member_type(rules, t, off, w, fields[(off, w)])
        base = s['base_text']
        if tail is not None:
            if s['kind'] == 'rd':
                new = f"GAME_GET_OFF({s['typ']}, {t}, {base}, {f}, {tail})"
            else:
                new = f"GAME_SET_OFF({s['typ']}, {t}, {base}, {f}, {tail}, {s['args'][1].strip()})"
        elif s['kind'] == 'rd':
            new = f"GAME_GET({t}, {base}, {f})"
            if s['typ'] != declared:
                new = f"GAME_GET_AS({s['typ']}, {t}, {base}, {f})"
        else:
            new = f"GAME_SET({t}, {base}, {f}, {s['args'][1].strip()})"
        found.append((s['start'], s['end'], new, rules['types'][t]['header']))
    # keep sites that contain no other found site
    keep = [x for x in found if not any(y is not x and x[0] < y[0] and y[1] <= x[1] for y in found)]
    for a, b, n, h in sorted(keep, reverse=True):
        text = text[:a] + n + text[b:]
    return text, keep


def cmd_apply(rules, src, dry):
    lay = layout(rules, src)
    total = 0
    for rel, p in source_files(src):
        text = open(p).read()
        orig, headers, count = text, set(), 0
        while True:
            text, keep = rewrite_pass(rules, lay, rel, text)
            if not keep:
                break
            count += len(keep)
            headers.update(x[3] for x in keep)
        if count:
            print(f"{rel}: {count}")
            total += count
            if not dry:
                text = ensure_includes(text, sorted(headers), rel)
                open(p, 'w').write(text)
    print(f"rewritten {total}")


def load_rules(path):
    if ':' in path:
        parts = [load_rules(x) for x in path.split(':')]
        merged = {'types': {}, 'rules': [], 'headers': {}}
        for r in parts:
            for k, v in r['types'].items():
                if k in merged['types']:
                    for key in ('names', 'decl'):
                        merged['types'][k].setdefault(key, {}).update(v.get(key, {}))
                else:
                    merged['types'][k] = v
            merged['rules'] += r['rules']
            merged['headers'].update(r.get('headers', {}))
        return merged
    return _load_rules(path)


def _load_rules(path):
    """JSON as before, or a directory holding types*.json and *.rules DSL files.

    DSL (one file per area), lines:
      @file render/model.c           following rules apply to this file
      var var2 = Type                every function in the file
      func.var var2 = Type           only inside func (Type '-' = leave raw)
      * var = Type                   same as a bare line; '#' starts a comment
      @global MACRO = Type           file '*' (a fixed-address macro base)
    """
    import glob
    if not os.path.isdir(path):
        return json.load(open(path))
    types, rules = {}, []
    heads = {}
    for f in sorted(glob.glob(path + '/types*.json')):
        for k, v in json.load(open(f)).items():
            if k == '_headers':
                heads.update(v)
                continue
            if k in types:
                for key in ('names', 'decl'):
                    types[k].setdefault(key, {}).update(v.get(key, {}))
                types[k].update({a: b for a, b in v.items() if a not in ('names', 'decl')})
            else:
                types[k] = v
    for f in sorted(glob.glob(path + '/*.rules')):
        cur = None
        for ln, line in enumerate(open(f), 1):
            line = line.split('#')[0].strip()
            if not line:
                continue
            if line.startswith('@file'):
                cur = line.split()[1]
                continue
            if line.startswith('@global'):
                lhs, ty = [x.strip() for x in line[len('@global'):].split('=')]
                for v in lhs.split():
                    rules.append({'file': '*', 'func': None, 'var': v, 'type': ty})
                continue
            lhs, ty = [x.strip() for x in line.split('=')]
            for tok in lhs.split():
                if ':' in tok:
                    fn, _, var = tok.partition(':')
                else:
                    fn, _, var = tok.rpartition('.')
                if tok.startswith('*'):
                    continue
                rules.append({'file': cur, 'func': fn or None, 'var': var, 'type': ty})
            if ty != '-' and ty not in types:
                raise SystemExit(f"{f}:{ln}: unknown type {ty}")
    return {'types': types, 'rules': rules, 'headers': heads}


if __name__ == '__main__':
    cmd = sys.argv[1]
    if cmd == 'scan':
        cmd_scan(sys.argv[2])
    elif cmd == 'scanall':
        cmd_scanall(sys.argv[2])
    else:
        rules = load_rules(sys.argv[2])
        harvest(sys.argv[3])
        if cmd == 'layout':
            cmd_layout(rules, sys.argv[3])
        elif cmd == 'genheaders':
            cmd_genheaders(rules, sys.argv[3], '--dry' in sys.argv)
        elif cmd == 'apply':
            cmd_apply(rules, sys.argv[3], '--dry' in sys.argv)
