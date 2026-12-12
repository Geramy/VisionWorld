"""First try of the second check pass for Vision World scripts, on top of luau-ast.

Usage: check_script.py LUAU_AST SCRIPT...
"""
import json
import pathlib
import re
import subprocess
import sys

GUIDE = pathlib.Path(__file__).parents[2] / "docs/scripting/ScriptGuide.md"
YIELD={'wait'}; YM={'attachTo','showHud'}; POINTS=set(re.findall(r'`"(\w+)"`',GUIDE.read_text()))
def tree(f): return json.loads(subprocess.run([sys.argv[1],f],capture_output=True).stdout)['root']
def kids(n):
    for k,v in n.items():
        if isinstance(v,dict): yield v
        elif isinstance(v,list): yield from (x for x in v if isinstance(x,dict))
def walk(n):
    yield n
    for c in kids(n): yield from walk(c)
line=lambda n:int(n['location'].split(',')[0])+1
def lint(f):
    root=tree(f); out=[]
    shared={v['name']+v['location'] for s in root['body'] if s['type']=='AstStatLocal' for v in s['vars']}
    reads=lambda n:any(x.get('type')=='AstExprLocal' and x['local']['name']+x['local']['location'] in shared for x in walk(n))
    fn={}
    for s in root['body']:
        if s['type']=='AstStatLocalFunction': fn[s['name']['name']]=s['func']
        if s['type']=='AstStatFunction' and 'global' in s['name']: fn[s['name']['global']]=s['func']
    def call(x):
        f=x['func']
        if f['type']=='AstExprGlobal': return None,f['global']
        if f['type']=='AstExprLocal': return None,f['local']['name']
        if f['type']=='AstExprIndexName':
            e=f['expr']; return (e.get('global') or e.get('local',{}).get('name')),f['index']
        return None,None
    def checks(c): return reads(c) or any(x.get('type')=='AstExprCall' and call(x)[1] in fn and reads(fn[call(x)[1]]) for x in walk(c))
    def run(n,st):
        t=n.get('type')
        if t=='AstExprFunction': run(n['body'],{'stale':None}); return
        if t in('AstStatIf','AstStatWhile'):
            for _ in range(2 if t=='AstStatWhile' else 1):
                run(n['condition'],st)
                if checks(n['condition']): st['stale']=None
                a=dict(st); run(n.get('thenbody') or n['body'],a)
                if t=='AstStatWhile': st['stale']=a['stale']
            if n.get('elsebody'): run(n['elsebody'],dict(st))
            if t=='AstStatWhile' and checks(n['condition']): st['stale']=None
            return
        if t in('AstStatFor','AstStatForIn'):
            for _ in range(2): run(n['body'],st)
            return
        for c in kids(n): run(c,st)
        if t=='AstExprCall':
            o,m=call(n)
            if o in('object','player') and m not in('id','name','isOwner','isFriend') and st['stale']:
                out.append((line(n),f"`{o}:{m}` runs after the wait in line {st['stale']} without checking whether things changed meanwhile (someone may have touched it again, left, or taken it off). Check your state, or a run number, after the wait.")); st['stale']=None
            if m in YIELD: st['stale']=line(n)
    for f in fn.values(): run(f['body'],{'stale':None})
    att=[x for x in walk(root) if x.get('type')=='AstExprCall' and call(x)[1]=='attachTo']
    if att and 'onDetach' not in fn: out.append((line(att[0]),'`attachTo` without `onDetach`: the player can take it off at any time.'))
    for name,f in fn.items():
        a=[x for x in walk(f) if x.get('type')=='AstExprCall' and call(x)[1]=='attachTo']
        if a:
            conds=[x['condition'] for x in walk(f) if x.get('type')=='AstStatIf' and line(x)<line(a[0])]
            whole=[c for c in conds if reads(c) and not any(x.get('type')=='AstExprIndexExpr' for x in walk(c))]
            if not whole: out.append((line(a[0]),'This object can be on only one player, but nothing checks whether someone else is wearing it. A table per player does not check that.'))
    for x in walk(root):
        if x.get('type')=='AstExprCall' and call(x)[1] in('attachTo','showHud'):
            for c in x['args']:
                if c['type']=='AstExprConstantString' and c is x['args'][1 if call(x)[1]=='attachTo' else 0] and c['value'] not in POINTS: out.append((line(x),f"unknown point {c['value']}"))
        if x.get('type')=='AstStatWhile' and not any(y.get('type')=='AstExprCall' and call(y)[1] in YIELD for y in walk(x['body'])) and x['condition'].get('type')=='AstExprConstantBool': out.append((line(x),'endless loop without `wait`'))
    return sorted(set(out))
if __name__=='__main__':
    for f in sys.argv[2:]:
        print(f); [print('   line',a,b) for a,b in lint(f)]
