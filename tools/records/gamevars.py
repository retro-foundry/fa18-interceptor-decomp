#!/usr/bin/env python3
"""Fixed-address game variables -> region structs.

  gamevars.py apply SRC [--dry]

Every rd_/wr_ whose address is a constant expression in the game's RAM
(0xC00000-0xC7FFFF: macro names, per-file enum constants, literals, plus
constant offsets) becomes GAME_VAR_GET/SET on a per-64KB-page struct
(Vars_C4 ...) written to game/game_vars.h. Names and doc comments come from
game/globals.h.
"""
import collections, json, os, re, sys, textwrap
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import recfix
from recfix import CALL, WIDTH, CT, split_args, source_files, ensure_includes

LO, HI = 0xC00000, 0xC80000
NUMRE = re.compile(r'^(0x[0-9A-Fa-f]+|\d+)[uUlL]*$')
DEFRE = re.compile(r'^[ \t]*#define[ \t]+([A-Za-z_]\w*)[ \t]+\(?(0x[0-9A-Fa-f]+)[uU]?\)?[ \t]*(?:/\*(.*?)\*/)?', re.M)
HEADER = 'game/game_vars.h'


def strip_parens(s):
    s = s.strip()
    while s.startswith('(') and s.endswith(')'):
        d = 0
        for i, c in enumerate(s):
            d += c == '('
            d -= c == ')'
            if d == 0 and i < len(s) - 1:
                break
        else:
            s = s[1:-1].strip()
            continue
        break
    return s


LOW = set('<>=&|^?:,')   # operators that bind looser than + and -


def split_terms(s):
    """top-level +/- split -> [(sign, term)]; None if a looser operator is at the top level"""
    out, d, cur, sign = [], 0, '', 1
    i = 0
    while i < len(s):
        c = s[i]
        if d == 0 and c in LOW and not s.startswith('->', i - 1 if c == '>' else i):
            return None
        if d == 0 and (s.startswith('++', i) or s.startswith('--', i)):
            return None
        if c == '(':
            d += 1
        elif c == ')':
            d -= 1
        if d == 0 and c in '+-' and cur.strip():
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


def term_value(t, rel):
    t = re.sub(r'\(\s*(gaddr|uint32_t|int32_t|unsigned)\s*\)', '', t).strip()
    t = strip_parens(t)
    if NUMRE.match(t):
        return int(re.sub(r'[uUlL]+$', '', t), 0)
    if re.fullmatch(r'[A-Z][A-Z0-9_]*', t):
        v = recfix.FILE_CONSTS.get(rel, {}).get(t)
        return v if v is not None else recfix.CONSTS.get(t)
    return None


def parse_indexed(a0, rel):
    """NAME [+ const...] + non-const terms -> (address, offset expression text) or None"""
    s = strip_parens(re.sub(r'\(\s*gaddr\s*\)', '', a0, count=1) if a0.strip().startswith('(gaddr)') else a0)
    terms = split_terms(s)
    if not terms or len(terms) < 2:
        return None
    total, rest, seen_const = 0, [], False
    for sign, t in terms:
        v = term_value(t, rel)
        if v is not None and not rest:
            total += sign * v
            seen_const = True
        else:
            rest.append((sign, t))
    if not seen_const or not rest or not (LO <= total < HI):
        return None
    # all remaining terms must be non-constant expressions (no later constants mixed in)
    parts = []
    for i, (sg, t) in enumerate(rest):
        if i == 0:
            parts.append(t if sg > 0 else f"-({t})")
        else:
            parts.append((' + ' if sg > 0 else ' - ') + t)
    txt = ''.join(parts)
    return total, txt


def parse_abs(a0, rel):
    s = strip_parens(re.sub(r'\(\s*gaddr\s*\)', '', a0))
    total, literal = 0, True
    terms = split_terms(s)
    if not terms:
        return None
    for sign, t in terms:
        v = term_value(t, rel)
        if v is None:
            return None
        literal = literal and bool(NUMRE.match(strip_parens(t).strip()))
        total += sign * v
    if LO <= total < HI:
        return total
    # a literal address below game RAM (a test's scratch fixture) gets its own page
    return total if literal and 0x1000 <= total < LO else None


def site_address(a0, rel):
    a = parse_abs(a0, rel)
    if a is not None:
        return a, None
    r = parse_indexed(a0, rel)
    return r if r else (None, None)


def collect(src):
    recfix.harvest(src)
    names = {}            # address -> (name, doc)
    with open(os.path.join(src, 'game/globals.h')) as f:
        for m in DEFRE.finditer(f.read()):
            a = int(m.group(2), 0)
            if LO <= a < HI:
                names.setdefault(a, (m.group(1), (m.group(3) or '').strip()))
    for rel, d in recfix.FILE_CONSTS.items():
        for n, v in sorted(d.items()):
            if LO <= v < HI:
                names.setdefault(v, (n, ''))
    sites = []
    for rel, p in source_files(src):
        if rel in ('game/memory.h', 'game/record.h', HEADER) or rel.endswith(('_records.h', '_layouts.h', 'game/records.h')):
            continue
        text = open(p).read()
        for m in CALL.finditer(text):
            args, end = split_args(text, m.end())
            if not args:
                continue
            a0 = text[args[0][0]:args[0][1]]
            addr, off = site_address(a0, rel)
            if addr is None:
                continue
            sites.append(dict(rel=rel, start=m.start(), end=end + 1, kind=m.group(1), typ=m.group(2),
                              args=[text[x:y] for x, y in args], addr=addr, off=off))
    return names, sites


def field_names(addrs_widths, names):
    """(addr,width) -> field name, unique per region"""
    sorted_macros = sorted(names)
    import bisect
    out, used = {}, collections.defaultdict(set)
    byaddr = collections.defaultdict(list)
    for a, w in addrs_widths:
        byaddr[a].append(w)
    for a in sorted(byaddr):
        if a in names:
            base = names[a][0].lower()
        else:
            i = bisect.bisect_right(sorted_macros, a) - 1
            m = sorted_macros[i] if i >= 0 else None
            if m is not None and a - m < 0x400 and (m >> 16) == (a >> 16):
                base = f"{names[m][0].lower()}_{a - m:02x}"
            else:
                base = f"var_{a:06X}"
        ws = sorted(byaddr[a], reverse=True)
        for k, w in enumerate(ws):
            nm = base if k == 0 else f"{base}_{ {1: 'byte', 2: 'word', 4: 'long'}[w] }"
            page = a >> 16
            while nm in used[page]:
                nm += f"_{a & 0xFFFF:04X}"
            used[page].add(nm)
            out[(a, w)] = nm
    return out


def build(src):
    names, sites = collect(src)
    cnt = collections.defaultdict(collections.Counter)    # (addr,width) -> Counter(type)
    for s in sites:
        cnt[(s['addr'], WIDTH[s['typ']])][s['typ']] += 1
    fname = field_names(list(cnt), names)
    return names, sites, cnt, fname


def region_rules(names, cnt, fname):
    pages = sorted({a >> 16 for a, _ in cnt})
    types, lay = {}, {}
    for pg in pages:
        t = f"Vars_{pg:02X}"
        base = pg << 16
        nm, docs = {}, {}
        lay[t] = {}
        for (a, w), c in cnt.items():
            if a >> 16 != pg:
                continue
            off = a - base
            lay[t][(off, w)] = c
            nm[f"0x{off:02X}/{w}"] = fname[(a, w)]
            if a in names and names[a][1]:
                docs[f"0x{off:02X}/{w}"] = ' '.join(names[a][1].split())
        types[t] = {'header': HEADER, 'names': nm, 'field_docs': docs, 'base': base,
                    'doc': f"Game variables in the 64 KB page at ${base:06X}, one field per address the code reads or writes."}
    return types, lay


def emit_header(src, types, lay):
    rules = {'types': types}
    out = ["#ifndef FA18_GAME_GAME_VARS_H", "#define FA18_GAME_GAME_VARS_H", "",
           "/* Game variables, by 64 KB page of RAM. Each struct names the variables the code",
           " * touches (docs from globals.h) and is read with GAME_VAR_GET / GAME_VAR_SET. */", "",
           '#include "game/record.h"']
    for t, d in types.items():
        text, manual = recfix.gen_struct(rules, t, lay)
        if manual:
            print("MANUAL", t, manual[:5])
        out += ['', f"/* {d['doc']} */", f"#define {t}_base 0x{d['base']:06X}u", text]
    out += ['', '#endif', '']
    open(os.path.join(src, HEADER), 'w').write('\n'.join(out))


def cmd_apply(src, dry):
    names, sites, cnt, fname = build(src)
    types, lay = region_rules(names, cnt, fname)
    if not dry:
        emit_header(src, types, lay)
    # rewrite, innermost first, per file
    byfile = collections.defaultdict(list)
    for s in sites:
        byfile[s['rel']].append(s)
    total = 0
    for rel, ss in byfile.items():
        p = os.path.join(src, rel)
        text = open(p).read()
        n = 0
        while True:
            _, cur = collect_file(text, rel)
            if not cur:
                break
            keep = [x for x in cur if not any(y is not x and x['start'] < y['start'] and y['end'] <= x['end'] for y in cur)]
            for s in sorted(keep, key=lambda x: -x['start']):
                t = f"Vars_{s['addr'] >> 16:02X}"
                f = fname[(s['addr'], WIDTH[s['typ']])]
                declared = recfix.member_type({'types': types}, t, s['addr'] - (s['addr'] >> 16 << 16), WIDTH[s['typ']],
                                              lay[t][(s['addr'] - (s['addr'] >> 16 << 16), WIDTH[s['typ']])])
                if s['off'] is not None:
                    if s['kind'] == 'rd':
                        new = f"GAME_VAR_GET_OFF({s['typ']}, {t}, {f}, {s['off']})"
                    else:
                        new = f"GAME_VAR_SET_OFF({s['typ']}, {t}, {f}, {s['off']}, {s['args'][1].strip()})"
                elif s['kind'] == 'rd':
                    new = f"GAME_VAR_GET({t}, {f})" if s['typ'] == declared else f"GAME_VAR_GET_AS({s['typ']}, {t}, {f})"
                else:
                    new = f"GAME_VAR_SET({t}, {f}, {s['args'][1].strip()})"
                text = text[:s['start']] + new + text[s['end']:]
            n += len(keep)
        if n:
            total += n
            if not dry:
                text = ensure_includes(text, [HEADER], rel)
                open(p, 'w').write(text)
            print(f"{rel}: {n}")
    print(f"vars rewritten {total}, fields {len(cnt)}, pages {len(types)}")


def collect_file(text, rel):
    out = []
    for m in CALL.finditer(text):
        args, end = split_args(text, m.end())
        if not args:
            continue
        a0 = text[args[0][0]:args[0][1]]
        addr, off = site_address(a0, rel)
        if addr is None:
            continue
        out.append(dict(rel=rel, start=m.start(), end=end + 1, kind=m.group(1), typ=m.group(2),
                        args=[text[x:y] for x, y in args], addr=addr, off=off))
    return None, out


if __name__ == '__main__':
    if sys.argv[1] == 'apply':
        cmd_apply(sys.argv[2], '--dry' in sys.argv)
