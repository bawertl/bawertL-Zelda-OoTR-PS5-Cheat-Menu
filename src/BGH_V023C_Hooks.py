# SPDX-License-Identifier: GPL-3.0-only
# Source anchor from the local game 1.1.1 combat detail extraction.
import re

def bgh23_definition(name, binary=False):
    # Match a complete definition at the beginning of a source line, just
    # as the successful Kampfdetail extractor does; not arbitrary substrings.
    pattern = (r'(?m)^[ \t]*void[ \t]+' + re.escape(name) +
               r'[ \t]*\([ \t]*Ctx[ \t]*\*[ \t]*__restrict[ \t]+A64_NOESC[ \t]+c[ \t]*\)[ \t]*\{[ \t]*\r?$')
    return re.compile(pattern.encode('ascii') if binary else pattern)

def bgh23_has_definition(s):
    return bgh23_definition('f_804bd8c0').search(s) is not None

# Only first, subtractive Life compare/exchange is modified. No copied game function.
BGH23_HEAD='void f_804bd8c0(Ctx *__restrict A64_NOESC c) {'
BGH23_START='L_804bdcdc:;\n'
BGH23_END='L_804bdd0c:;'
BGH23_CAS='{ uint64_t _a = c->x[13]; uint32_t _e = (uint32_t)c->x[11]; __atomic_compare_exchange_n((uint32_t *)A64_PTR(_a), &_e, (uint32_t)c->x[12], 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); A64_MARK(_a, 4); c->x[11] = (uint64_t)_e; }\n'
BGH23_DECL='\n#if defined(__PROSPERO__)\nextern void bgh23_combat_commit(Ctx *c);\n#endif\n'
BGH23_CALL='#if defined(__PROSPERO__)\n    bgh23_combat_commit(c);\n#endif\n'
BGH23_INCLUDE='#include "a64.h"\n'

def bgh23_combat_site(body,already=False):
    if len(list(bgh23_definition('f_804bd8c0').finditer(body)))!=1 or body.count(BGH23_START)!=1 or body.count(BGH23_END)!=1:
        raise RuntimeError('Combat health function/labels missing or ambiguous')
    start=body.index(BGH23_START);end=body.index(BGH23_END,start)
    segment=body[start:end]
    if segment.count(BGH23_CAS)!=1 or 'c->x[13]=_r;' not in segment or 'c->x[12] = _r;' not in segment:
        raise RuntimeError('Unsupported combat Life CAS')
    off=start+segment.index(BGH23_CAS)
    if already:
        if body.count(BGH23_CALL)!=1 or body[off-len(BGH23_CALL):off]!=BGH23_CALL:
            raise RuntimeError('Combat hook missing/misplaced')
    elif 'bgh23_combat_commit' in body:
        raise RuntimeError('Existing combat hook; restore first')
    return off

def bgh23_combat_hooks(s):
    if not bgh23_has_definition(s):return s
    crlf='\r\n' in s
    t=s.replace('\r\n','\n')
    defs=list(bgh23_definition('f_804bd8c0').finditer(t))
    if len(defs)!=1 or t.count(BGH23_INCLUDE)!=1:raise RuntimeError('Ambiguous combat source')
    a=defs[0].start()
    end=re.compile(r'(?m)^\}[ \t]*$').search(t,defs[0].end())
    if end is None:raise RuntimeError('Unterminated health function')
    b=end.end()
    body=t[a:b];present=BGH23_CALL in body
    off=bgh23_combat_site(body,present)
    if present:
        if t.count(BGH23_DECL)!=1:raise RuntimeError('Combat declaration missing or ambiguous')
        return s
    if BGH23_DECL in t:raise RuntimeError('Partial combat source patch')
    at=a+off
    t=t[:at]+BGH23_CALL+t[at:]
    t=t.replace(BGH23_INCLUDE,BGH23_INCLUDE+BGH23_DECL,1)
    return t.replace('\n','\r\n') if crlf else t

def bgh23_combat_result(result):
    # The upstream patch_file may return source text or source plus metadata.
    if isinstance(result,str):
        if not bgh23_has_definition(result):raise RuntimeError('Combat lifter lost target function')
        return bgh23_combat_hooks(result)
    if isinstance(result,(tuple,list)):
        indices=[i for i,v in enumerate(result) if isinstance(v,str) and bgh23_has_definition(v)]
        if len(indices)!=1:raise RuntimeError('Unsupported combat lifter result')
        out=list(result);i=indices[0];out[i]=bgh23_combat_hooks(out[i])
        return tuple(out) if isinstance(result,tuple) else out
    raise RuntimeError('Unsupported combat lifter result type')
