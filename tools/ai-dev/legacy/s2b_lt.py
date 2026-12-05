import json,subprocess,os,sys
exec(open('/tmp/s2b/all.py').read().split('for name in')[0].replace('sys.path=[p for p in sys.path if p]\n',''))
ex=json.load(open('/home/claude/openshores-experimental/docs/ai/examples/stage2-lift-only-ship.json'))
P=[p for p in ex['parts'] if p.get('group')!='Greeble']
for p in P:
    if p['type']=='hull':
        for v in p['vertices']:
            if v[2]==24: v[2]=35
def raised(ref,new):
    out=[]
    r=next(p for p in P if p.get('ref')==ref)
    i=P.index(r)
    for q in (r,P[i+1]):
        n=json.loads(json.dumps(q))
        for v in n['vertices']: v[2]+=10.5
        n['group']=new
        if 'ref' in n: n['ref']=new
        out.append(n)
    return out
lift=next(i for i,p in enumerate(P) if p['type']=='turboLift')
P[lift:lift]=raised('Quarters','Loft')
l=next(p for p in P if p['type']=='turboLift'); l['stops'].append({'name':'Deck 3','offset':[0,0,21],'landing':'Loft'})
P.append({'type':'walkPath','group':'Loft','from':[0,-8,23.14],'to':[4.6,1,23.14]})
P.append({'type':'walkPath','group':'Loft','from':[0,-8,23.14],'to':[0,-18,23.14]})
ex['parts']=P; json.dump(ex,open('lift3.json','w'))
soh='/tmp/s2b/lift3.SoH'; o=run('mksoh','/tmp/s2b/lift3.json',soh); print([x for x in o.splitlines() if 'saved' in x])
o=run('edit',soh); d=json.load(open('/tmp/edit/base.export'));Q=d['parts']
def E(p): return {k:p[k] for k in('type','min','max') if k in p}
L=next(p for p in Q if p['type']=='Turbo Lift'); print(L['id'],L['stops'],L['atStop'],L['min'],L['max'])
for p in Q:
    if p['type'] in('Room','Hull') or (p.get('door') or {}).get('turboLiftDoor'): print(p['id'],p['type'],p['min'],p['max'],(p.get('door') or {}).get('stop'))
def room(z):
    p=next(p for p in Q if p['type']=='Room' and abs(p['min'][2]-z)<.1 and p['min'][1]<-29); return p
q=room(11)
rm={'op':'removeStop','id':L['id'],'expect':E(L),'stop':'Deck 2'}
def save(n,**k): json.dump(dict(format='openshores-ai-import',version=1,**k),open(n,'w'),indent=1)
paths=[]
save('la.json',changes=[rm])
add={'type':'liftStop','lift':'lift','name':'Quarters','offset':[0,0,10.5],'landing':'quarters','group':'Quarters'}
save('lmove.json',changes=[rm],refs={'lift':{'id':L['id'],'expect':E(L)},'quarters':{'id':q['id'],'expect':E(q)}},parts=[add])
one=[rm,{'op':'removeStop','id':L['id'],'expect':E(L),'stop':'Deck 3'}]
save('lbad.json',changes=one); save('lbad2.json',changes=[{**rm,'stop':'Deck 9'}])
o=run('edit',soh,'/tmp/s2b/la.json','/tmp/s2b/lmove.json','/tmp/s2b/lbad.json','/tmp/s2b/lbad2.json'); print(o[o.find('=='):])

def get(f): return {p['id']:p for p in json.load(open(f))['parts']}
def A(p): return round(sum(area([p['vertices'][k] for k in x['v']]) for x in p['faces']),1)
for f in ('la','lmove'):
    b=get(f+'.json.before'); a=get(f+'.json.after')
    for i in (8,4,28):
        print(f,i,b[i]['type'],len(b[i]['faces']),A(b[i]),b[i]['min'],b[i]['max'],'->',len(a[i]['faces']),A(a[i]),a[i]['min'],a[i]['max'])
    print([s['name'] for s in a[28]['stops']],a[28]['atStop'])
    for i,p in a.items():
        if i not in b or (p.get('door') or {}).get('stop') in('Deck 2','Quarters'): print('  new',i,p['type'],p.get('min'),p.get('max'),(p.get('door') or {}).get('stop'),p.get('associatedPart'))
    print('  deck2 before',[(i,b[i]['min'],b[i]['max']) for i in(32,33,34)])
# add back on the design left by the first file
soh2='/tmp/s2b/lift_after_a.SoH'
env['ZZ_SAVE']=soh2; run('edit',soh,'/tmp/s2b/la.json'); del env['ZZ_SAVE']
run('edit',soh2); Q=json.load(open('/tmp/edit/base.export'))['parts']
L=next(p for p in Q if p['type']=='Turbo Lift'); q=next(p for p in Q if p['id']==8)
save('lb.json',refs={'lift':{'id':L['id'],'expect':E(L)},'quarters':{'id':8,'expect':E(q)}},parts=[add])
env['ZZ_SAVE']='/tmp/s2b/lift_after_b.SoH'; o=run('edit',soh2,'/tmp/s2b/lb.json'); del env['ZZ_SAVE']
print(o[o.find('=='):])
a=get('lb.json.after'); print(A(a[8]),[s['name'] for s in a[28]['stops']])
print([s for p in a.values() if p['type']=='Walk Path' for s in p.get('segments',[]) if 'lift' in s][:6])
for f in ('lift_after_a','lift_after_b'): 
    o=run('/dev/null') if False else None
