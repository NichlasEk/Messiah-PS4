#!/usr/bin/env python3
"""Source syntax/include inventory, not a preprocessor, compiler or VM API claim."""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path, PureWindowsPath
import re

COMMENTS=re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/',re.S)
CALL=re.compile(r'\b([A-Za-z_]\w*)\s*\(')


def scrub(source, strings=False):
    def replace(m):
        text=m.group()
        if text.startswith(('/',)) or strings:
            return ''.join('\n' if c=='\n' else ' ' for c in text)
        return text
    return COMMENTS.sub(replace,source)


def shapes(source):
    clean=scrub(source,strings=True);comments_clean=scrub(source);calls=[];unclosed=[]
    for match in CALL.finditer(clean):
        start=match.end();depth=1;commas=0;pos=start
        while pos<len(clean) and depth:
            c=clean[pos]
            if c=='(':depth+=1
            elif c==')':depth-=1
            elif c==',' and depth==1:commas+=1
            pos+=1
        if depth:
            unclosed.append({'name':match[1],'line':clean.count('\n',0,match.start())+1});continue
        # Strings were blanked for matching, but still count as an argument.
        args=comments_clean[start:pos-1].strip()
        calls.append((match[1],commas+1 if args else 0,clean[pos:].lstrip().startswith('{')))
    return calls,unclosed


def catalog(root):
    paths={p.relative_to(root).as_posix().casefold():p for p in root.rglob('*') if p.is_file()}
    sources={key:p for key,p in paths.items() if (key.startswith('messiahscripts/') and p.suffix.lower() in ('.h','.hxx','.spt')) or key=='char.spt'}
    frequencies=Counter();arities=defaultdict(Counter);blocks=Counter();includes={};issues=[]
    for key,path in sorted(sources.items()):
        source=path.read_text(encoding='latin1')
        calls,unclosed=shapes(source)
        for name,argc,block in calls:
            frequencies[name]+=1;arities[name][argc]+=1
            if block:blocks[name]+=1
        issues.extend({'file':key,**x} for x in unclosed)
        refs=[]
        for raw in re.findall(r'^\s*#\s*include\s*"([^"]+)"',scrub(source),re.M):
            win=PureWindowsPath(raw)
            if win.drive or win.root or '..' in win.parts:
                refs.append({'name':raw,'error':'nonlocal include'});continue
            name='/'.join(win.parts).casefold()
            relative=(PureWindowsPath(key).parent/win).as_posix().casefold()
            resolved=name if name in sources else relative if relative in sources else None
            refs.append({'name':raw,'resolved':resolved})
        includes[key]=refs
    visited=set();pending=['char.spt']
    while pending:
        key=pending.pop()
        if key in visited or key not in sources:continue
        visited.add(key);pending.extend(r['resolved'] for r in includes[key] if r.get('resolved'))
    return {'source_files':len(sources),'possible_entry_closure_files':len(visited),
            'missing_includes':[{'file':k,**r} for k,refs in includes.items() for r in refs if not r.get('resolved')],
            'include_graph':includes,'call_shape_count':sum(frequencies.values()),
            'distinct_call_names':len(frequencies),'call_shapes':dict(frequencies.most_common()),
            'arities':{k:dict(v) for k,v in sorted(arities.items())},'block_head_shapes':dict(blocks),
            'unclosed_parentheses':issues,
            'limitations':'No macro expansion or conditional preprocessing. Calls include controls/declarations; not confirmed engine API coverage.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('installation',type=Path);a=p.parse_args()
    print(json.dumps(catalog(a.installation),indent=2))
