# BGH v0.2.2 experimental dive hooks: exact sites from OoT 1.1.1.
DIVE_DECL = '\n#if defined(__PROSPERO__)\nextern int bgh_dive_limits(uint64_t actor, int needed);\nextern void bgh_dive_depth(Ctx *c, uint64_t actor);\n#endif\n'
DEPTH = 'c->x[30] = 0x8282e60cULL; f_83044740(c);\n'
COUNT = 'if ((c->n == c->v) && !c->z) { goto L_8282ea3c; }\n'
DEPTH_ADD = '#if defined(__PROSPERO__)\n    bgh_dive_depth(c, c->x[21]);\n#endif\n'
COUNT_ADD = '#if defined(__PROSPERO__)\n    if (bgh_dive_limits(c->x[21], c->x[8]!=0 || ((c->n == c->v) && !c->z))) { c->x[8]=0; } else\n#endif\n'
DIVE_CONTEXT = ['void f_8282e5d0(Ctx *__restrict A64_NOESC c) {', 'void f_8282e8a0(Ctx *__restrict A64_NOESC c) {', '    { uint64_t _r = c->x[24] ^ 0x1ULL; _r &= 0xFFFFFFFFULL; c->x[9] = _r; }', '    { { uint64_t _v=recomp_load32(c,(c->x[19]+48ULL)); a64_vset64(c->vreg[1],_v); } }']

def _span(s, head):
    start=s.find(head)
    if start<0 or s.find(head,start+len(head))>=0:raise RuntimeError('Missing/ambiguous diving function: '+head)
    end=s.find('\n}',start)
    if end<0:raise RuntimeError('Unterminated diving function')
    return start,end+2

def _checks(s):
    start,end=_span(s,DIVE_CONTEXT[0]); first=s[start:end]
    start,end=_span(s,DIVE_CONTEXT[1]); second=s[start:end]
    if first.count(DEPTH)!=1 or second.count(COUNT)!=1 or any(second.count(k)!=1 for k in DIVE_CONTEXT[2:]):
        raise RuntimeError('BGH diving: unsupported action code')
    if s.count(DEPTH)!=1 or s.count(COUNT)!=1:raise RuntimeError('Ambiguous diving anchors')

def bgh_dive_hooks(s):
    if not any(k in s for k in DIVE_CONTEXT[:2]): return s
    if DEPTH_ADD in s and COUNT_ADD in s and DIVE_DECL in s:return s
    _checks(s)
    anchor = '#include "a64.h"\n'
    if s.count(anchor)!=1:raise RuntimeError('BGH diving: missing include anchor')
    return s.replace(anchor,anchor+DIVE_DECL,1).replace(DEPTH,DEPTH+DEPTH_ADD,1).replace(COUNT,COUNT_ADD+COUNT,1)

import mmap

def plan(root):
    p=root/'work/lift/sa/gen/code_033.c'
    if not p.is_file():raise RuntimeError('Expected generated code_033.c missing')
    changes=[]
    with p.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
        newline=b'\r\n' if mm.find(b'#include "a64.h"\r\n')>=0 else b'\n'
        def enc(s):return s.encode().replace(b'\n',newline)
        def unique(s):
            b=enc(s);i=mm.find(b)
            if i<0 or mm.find(b,i+len(b))>=0:raise RuntimeError('Diving source anchor missing/ambiguous: '+s[:70])
            return i
        for head,anchors in [(DIVE_CONTEXT[0],[DEPTH]),(DIVE_CONTEXT[1],[COUNT]+DIVE_CONTEXT[2:])]:
            start=unique(head);end=mm.find(newline+b'}',start)
            if end<0:raise RuntimeError('Unterminated diving function')
            body=mm[start:end+len(newline)+1].decode().replace('\r\n','\n')
            if any(body.count(k)!=1 for k in anchors):raise RuntimeError('Unsupported diving function: '+head)
        if mm.find(b'bgh_dive_limits')>=0:raise RuntimeError('Existing diving patch')
        a='#include "a64.h"\n'; changes.append((unique(a)+len(enc(a)),enc(DIVE_DECL)))
        changes.append((unique(DEPTH)+len(enc(DEPTH)),enc(DEPTH_ADD)))
        changes.append((unique(COUNT),enc(COUNT_ADD)))
    return {p:changes}

def lifter_text(s):
    anchor='def patch_file(s, name, protect_hearts=False):'
    if s.count(anchor)!=1:raise RuntimeError('Diving lifter anchor missing')
    # inject only definitions, not installer-side Python imports
    helper=__import__('pathlib').Path(__file__).read_text().split('\nimport mmap\n',1)[0]
    old='    out = bgh_v2_hooks(s) if protect_hearts else s'
    if s.count(old)!=1:raise RuntimeError('Existing BGH lifter hook missing')
    return s.replace(anchor,helper+'\n'+anchor,1).replace(old,'    out = bgh_dive_hooks(bgh_v2_hooks(s)) if protect_hearts else s',1)


def verify_sources(root):
    p=root/'work/lift/sa/gen/code_033.c'
    with p.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as mm:
        for needle in (b'bgh_dive_depth(c, c->x[21]);',b'bgh_dive_limits(c->x[21],'):
            if mm.find(needle)<0:raise RuntimeError('Diving generated hook missing; do not transfer.')
