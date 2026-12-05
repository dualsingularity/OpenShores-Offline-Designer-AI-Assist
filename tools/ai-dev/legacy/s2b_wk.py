import json,subprocess,os,re
exec(open('/tmp/s2b/all.py').read().split('for name in')[0].replace('sys.path=[p for p in sys.path if p]\n',''))
ex=json.load(open('/home/claude/openshores-experimental/docs/ai/examples/canopy-ship.json'))
soh='/tmp/s2b/w.SoH'; run('mksoh','/home/claude/openshores-experimental/docs/ai/examples/canopy-ship.json',soh); run('edit',soh)
d=json.load(open('/tmp/edit/base.export'));P=d['parts']
def E(p): return {k:p[k] for k in('type','min','max') if k in p}
def src(ref): return next(p for p in ex['parts'] if p.get('ref')==ref)
def find(t,s):
    lo=[min(c) for c in zip(*s['vertices'])];hi=[max(c) for c in zip(*s['vertices'])]
    return min((p for p in P if p['type']==t),key=lambda p:sum(abs(a-b) for a,b in zip(p['min']+p['max'],lo+hi)))
hullref=next(p['ref'] for p in ex['parts'] if p['type']=='hull' and p.get('ref'))
walls={'Bridge':find('Room',src('Bridge')),hullref:find('Hull',src(hullref))}
openings=[p for p in ex['parts'] if p['type'] in('door','hullDoor','window') and set(p['walls'])&set(walls)]
def match(o):
    c=[(a+b)/2 for a,b in zip(o['min'],o['max'])]
    want={'door':'Automatic Door','hullDoor':'Hull Door','window':'Window'}[o['type']]
    cands=[p for p in P if p['type']==want and all(o['min'][k]-.3<=(p['min'][k]+p['max'][k])/2<=o['max'][k]+.3 for k in(1,2) )]
    return [p for p in P if p['type']==want and all(p['max'][k]>o['min'][k]+.05 and p['min'][k]<o['max'][k]-.05 for k in range(3))]
ids={}
for o in openings:
    for p in match(o): ids[p['id']]=p
print([(i,p['type'],p['min'],p['max']) for i,p in ids.items()])
slant=set()
def mk(ch):
    json.dump({'format':'openshores-ai-import','version':1,'changes':ch},open('/tmp/s2b/w0.json','w'));return run('edit',soh,'/tmp/s2b/w0.json')
for i,p in ids.items():
    o=mk([{'op':'removeOpening','id':i,'expect':E(p)}])
    if 'refused' in o: slant.add(i); print(i,re.search('refused.*',o)[0])
changes=[{'op':'removeOpening','id':i,'expect':E(p)} for i,p in ids.items() if i not in slant]
changes+=[{'op':'delete','id':i,'expect':E(ids[i])} for i in slant]
changes+=[{'op':'delete','id':p['id'],'expect':E(p)} for p in P if p.get('associatedPart') in slant]
refs={}
for name,w in walls.items():
    s=src(name); changes.append({'op':'replace','id':w['id'],'expect':E(w),'shape':{'vertices':s['vertices'],'faces':s['faces']}})
    refs[name]={'id':w['id'],'expect':E(w)}
for p in ex['parts']:
    if p['type']=='room' and p.get('ref') and p['ref'] not in refs and any(p['ref'] in o['walls'] for o in openings):
        w=find('Room',p); refs[p['ref']]={'id':w['id'],'expect':E(w)}
json.dump({'format':'openshores-ai-import','version':1,'changes':changes,'refs':refs,'parts':openings},open('/tmp/s2b/w1.json','w'))
o=run('edit',soh,'/tmp/s2b/w1.json'); print(o[o.find('=='):][-3000:])
if 'changed=' in o:
    for f in ('w1.json.before','w1.json.after'):
        for p in json.load(open('/tmp/s2b/'+f))['parts']:
            if p['type'] in('Room','Hull'):
                V=p['vertices'];print(f[8:],p['id'],round(sum(area([V[k] for k in x['v']]) for x in p['faces']),1),p['min'],p['max'])
