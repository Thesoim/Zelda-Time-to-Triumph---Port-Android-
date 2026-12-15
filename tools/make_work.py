import json,re
k=json.load(open('assets/keys.json')); final=k[:1413]+k[1545:1754]
CH=re.compile(r"^(.*?)(\*+)\s+(YES \?\s+no|yes\s+NO \?|RIGHT \?\s+wrong|right\s+WRONG \?)\s*$",re.S)
items=[];qm={};choice={}
for i,x in enumerate(final):
    m=CH.match(x)
    if m:
        q=m.group(1)
        if q not in qm: qm[q]=len(items); items.append(q)
        kind=m.group(3); choice[i]=(qm[q],m.group(2),'yn' if kind.lower().startswith(('yes','yeah')) else 'rw', 1 if kind.startswith(('YES','RIGHT')) else 2)
    else: items.append(x)
json.dump({'final':final,'items':items,'choice':{str(a):b for a,b in choice.items()}},open('assets/work.json','w'))
print(len(items))
