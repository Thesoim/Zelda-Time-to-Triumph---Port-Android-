import json,re,glob
w=json.load(open('assets/work.json'))
final=w['final']; items=w['items']; choice={int(k):v for k,v in w['choice'].items()}
ar={}
for f in sorted(glob.glob('tr/b*.txt')):
    for line in open(f,encoding='utf-8').read().split('\n'):
        if ' ||| ' not in line: continue
        i,v=line.split(' ||| ',1); ar[int(i)]=v.rstrip('\n')
print('translated',len(ar),'of',len(items))
missing=[i for i in range(len(items)) if i not in ar]
print('missing',missing[:50],len(missing))
# map items -> keys
out=[]
it_index={}
# rebuild item index per final key in order (same procedure as work build)
k=0
final_to_item={}
qmap={}
for i,x in enumerate(final):
    if i in choice:
        final_to_item[i]=choice[i][0]
    else:
        final_to_item[i]=None
# items for non-choice keys appear in order interleaved with questions; recompute
pos=0; seenq=set(); idx_map={}
for i,x in enumerate(final):
    if i in choice:
        q=choice[i][0]
        if q not in seenq: seenq.add(q); pos+=1
        idx_map[i]=q
    else:
        idx_map[i]=pos; pos+=1
assert pos==len(items),(pos,len(items))
lines=[]
n=0
for i,key in enumerate(final):
    it=idx_map[i]
    if it not in ar: continue
    a=ar[it]
    if i in choice:
        q,stars,typ,sel=choice[i]
        yes,no=('نعم','لا') if typ=='yn' else ('صحيح','خطأ')
        sep='        '
        line=('> '+yes+sep+no) if sel==1 else (yes+sep+'> '+no)
        a=a+stars+'~'+line
    # tabs/newlines safe
    key_s=key.replace('\n','\\n'); a=a.replace('\n','\\n')
    lines.append(key_s+'\t'+a); n+=1
extra=open('assets/ar_ui.txt',encoding='utf-8').read()
import re as _re
for _l in extra.rstrip('\n').split('\n'):
    _k,_v=_l.split('\t',1); lines.append(_re.sub(r'[0-9]+','#',_k)+'\t'+_v)  # normalize_extra
open('assets/ar.txt','w',encoding='utf-8').write('# Zelda Time to Triumph - Arabic dictionary (English key -> Arabic). # = number placeholder\n'+'\n'.join(lines)+'\n')
print('entries',n)
