import json
d=json.load(open('/tmp/exps/stage4-fittings-ship.json'))
P={p['id']:p for p in d['parts']}
orig={p['id']:p for p in json.load(open('/tmp/exps/stage4-fittings-ship.json'))['parts']}
key=lambda p:(p['type'],str(p.get('min')),str(p.get('max')))
now={key(p):i for i,p in P.items()}
M=lambda i: now[key(orig[i])]
def ex(i):
    e={'type':P[i]['type']}
    if 'min' in P[i]: e['min']=P[i]['min']; e['max']=P[i]['max']
    return e
def ch(op,i,**k): return dict(op=op,id=M(i),expect=ex(M(i)),**k)
c=[ch('repaint',8,faces=[0,1],paint='#804020',texture=3),ch('repaint',14,paint='#2060c0'),ch('repaint',11,effect='powerPlant',faces=[0]),
 ch('repaint',24,selfIllumination=0.5),ch('move',24,by=[0,2,0]),ch('move',25,by=[0,2,0]),
 ch('move',31,rotate={'about':[5,-1,0.5],'degrees':90}),ch('move',45,by=[0,-1,0]),
 ch('delete',23),ch('delete',29),ch('delete',26),ch('delete',50)]
f={'format':'openshores-ai-import','version':1,'changes':c,'parts':[
 {'type':'walkPath','from':[0,21,2.14],'to':[6,21,2.14]},
 {'type':'camera','at':[0,0,40],'look':[0,1,0]},
 {'type':'gameTable','at':[0,25,0.5]}]}
json.dump(f,open('ok.json','w'))
def bad(name,changes,parts=[]):
    json.dump({'format':'openshores-ai-import','version':1,'changes':changes,'parts':parts},open('bad_%s.json'%name,'w'))
s=ch('move',24,by=[1,0,0]); s['expect']['min']=[0,0,0]; bad('stale',[s])
t=ch('delete',23); t['expect']['type']='Room'; bad('type',[t])
bad('linked',[ch('delete',14)])
bad('missing',[dict(op='delete',id=999,expect={'type':'x'})])
bad('both',[ch('delete',23),ch('move',23,by=[1,0,0])])
bad('void',[ch('repaint',5,paint='#ff0000')])
bad('nothing',[ch('repaint',8,texture=P[M(8)]['faces'][0]['texture'],faces=[0])])
bad('face',[ch('repaint',8,paint='#ff0000',faces=[99])])
bad('path',[ch('delete',23)],[{'type':'walkPath','from':[8,0,2.14],'to':[10,0,2.14]}])
# whole door removal, and door move
json.dump({'format':'openshores-ai-import','version':1,'changes':[ch('delete',12),ch('delete',13),ch('delete',14)]},open('deldoor.json','w'))
json.dump({'format':'openshores-ai-import','version':1,'changes':[ch('move',14,by=[2,0,0])]},open('movedoor.json','w'))
