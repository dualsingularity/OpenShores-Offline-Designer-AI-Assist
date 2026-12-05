import json
d=json.load(open('/tmp/edit/base.export'))
P={p['id']:p for p in d['parts']}
def F(t,x=None,y=None,n=0):
    r=sorted([p for p in P.values() if p['type']==t and (x is None or abs(p['min'][0]-x)<.1) and (y is None or abs(p['min'][1]-y)<.1)],key=lambda p:str(p.get('min')))
    return r[n]['id']
def ex(i):
    e={'type':P[i]['type']}
    if 'min' in P[i]: e['min']=P[i]['min']; e['max']=P[i]['max']
    return e
def ch(op,i,**k): return dict(op=op,id=i,expect=ex(i),**k)
room=F('Room',y=-12); door=F('Automatic Door',y=0); hull=F('Hull'); mesh=F('Mesh',x=-12.8); berth=F('Crew Berth',x=-12.6404)
table=F('Game Table'); name=F("Berth Assignee's Name",x=-12); decal=F('Decal',x=-18.05); cam=F('Camera',y=-8.8202); mission=F('Mission Status'); void=F('Room Void',x=-14.36,y=-10.36)
doorvoid=[p['id'] for p in P.values() if p.get('associatedPart')==door]
c=[ch('repaint',room,faces=[0,1],paint='#804020',texture=3),ch('repaint',door,paint='#2060c0'),ch('repaint',hull,effect='powerPlant',faces=[0]),
 ch('repaint',mesh,selfIllumination=0.5),ch('move',mesh,by=[0,2,0]),ch('move',berth,by=[0,2,0]),
 ch('move',table,rotate={'about':[5,-1,0.5],'degrees':90}),ch('move',mission,by=[0,-1,0]),
 ch('delete',decal),ch('delete',cam),ch('delete',name),ch('delete',F('World Map'))]
def dump(n,changes,parts=[]): json.dump({'format':'openshores-ai-import','version':1,'changes':changes,'parts':parts},open(n+'.json','w'))
dump('ok',c,[{'type':'walkPath','from':[0,21,2.14],'to':[6,21,2.14]},{'type':'camera','at':[0,0,40],'look':[0,1,0]},{'type':'gameTable','at':[0,25,0.5]}])
dump('deldoor',[ch('delete',i) for i in [door]+doorvoid]); dump('movedoor',[ch('move',door,by=[2,0,0])])
s=ch('move',mesh,by=[1,0,0]); s['expect']['min']=[0,0,0]; dump('bad_stale',[s])
t=ch('delete',decal); t['expect']['type']='Room'; dump('bad_type',[t])
dump('bad_linked',[ch('delete',door)]); dump('bad_missing',[dict(op='delete',id=999,expect={'type':'x'})])
dump('bad_both',[ch('delete',decal),ch('move',decal,by=[1,0,0])]); dump('bad_void',[ch('repaint',void,paint='#ff0000')])
dump('bad_nothing',[ch('repaint',room,texture=P[room]['faces'][0]['texture'],faces=[0])]); dump('bad_face',[ch('repaint',room,paint='#ff0000',faces=[99])])
dump('bad_path',[ch('delete',decal)],[{'type':'walkPath','from':[8,0,2.14],'to':[10,0,2.14]}])
