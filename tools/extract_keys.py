import re,glob,json
L=re.compile(r'"((?:[^"\\\n]|\\.)*)"')
def norm(s): return re.sub(r'[0-9]+','#',s)
def unesc(s): return s.replace('\\"','"').replace("\\'","'").replace('\\\\','\\')
keys=[]
def add(k):
    k=norm(k)
    if k and k not in keys: keys.append(k)
s=open('game/Texte.cpp',encoding='latin1').read()
for m in re.finditer(r'(?m)^\s*case\s+(\d+)\s*:(.*?)(?=^\s*case\s+\d+\s*:|\Z)',s,re.S):
    body=m.group(2)
    # statements texte = expr; / buffer = expr;
    for st in re.finditer(r'\b(?:texte|buffer)\s*=\s*([^;]*);',body):
        expr=st.group(1)
        if not L.search(expr): continue
        parts=re.findall(r'"((?:[^"\\\n]|\\.)*)"|(os2?\.str\(\))',expr)
        out=''.join(unesc(a) if a or not b else '#' for a,b in parts) if parts else ''
        # fix: literal tokens vs os tokens
        out=''
        for a,b in parts:
            out+= '#' if b else unesc(a)
        add(out)
    # os << "literal" (currency names etc.)
    for lit in re.findall(r'os\s*<<\s*"([^"]*)"',body): add(lit)
    for lit in re.findall(r'<<\s*\(?[^;"]*\)?\s*<<\s*"([^"]*)"',body): add('#'+lit)
ntext=len(keys)
ui=[]
for f in sorted(glob.glob('game/*.cpp')):
    if f.endswith(('Texte.cpp','Arabic.cpp')): continue
    for l in open(f,encoding='latin1').read().splitlines():
        if l.strip().startswith('//'): continue
        for x in L.findall(l):
            if x.startswith(('data/','%')) or x.endswith(('.png','.dat','.h','.ogg','.it','.map','.txt')) or len(x)<2: continue
            if not re.search('[A-Za-z]{2}',x): continue
            if x in ('Time to Triumph',) or x.startswith(('ios::',)): continue
            k=norm(unesc(x))
            if k not in keys and k not in ui: ui.append(k)
keys+=ui
json.dump(keys,open('assets/keys.json','w'))
print('dialog keys',ntext,'ui keys',len(ui),'total',len(keys))
