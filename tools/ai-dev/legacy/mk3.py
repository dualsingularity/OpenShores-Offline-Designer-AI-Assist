import json
d=json.load(open('/tmp/edit/base.export'))
P={p['id']:p for p in d['parts']}
def F(t,y=None,x=None):
    r=[p for p in P.values() if p['type']==t and (y is None or abs(p['min'][1]-y)<.1) and (x is None or abs(p['min'][0]-x)<.1)]
    return r[0]['id']
def ex(i):
    e={'type':P[i]['type']}
    if 'min' in P[i]: e['min']=P[i]['min']; e['max']=P[i]['max']
    return e
def R(i): return {'id':i,'expect':ex(i)}
bridge=F('Room',y=12); lounge=F('Room',y=-12); quart=F('Room',y=-34); hull=F('Hull'); lv=F('Room Void',y=-10.36); berth=F('Crew Berth',x=-12.6404)
for p in P.values():
    if p['type']=='Room': print('#',p['id'],p['min'],p['max'])
def dump(n,refs,parts,changes=[]): json.dump({'format':'openshores-ai-import','version':1,'refs':refs,'changes':changes,'parts':parts},open(n+'.json','w'))
refs={'bridge':R(bridge),'lounge':R(lounge),'quarters':R(quart),'hull':R(hull),'loungeVoid':R(lv),'bunk':R(berth)}
door={'type':'door','walls':['lounge','quarters'],'min':[6,-15,0.5],'max':[12,-11,9.5]}
dump('c_door',refs,[door])
dump('c_win',refs,[{'type':'window','walls':['lounge','hull'],'through':'x','min':[14,-9,4],'max':[19,-5,8]}])
dump('c_hull',refs,[{'type':'hullDoor','walls':['quarters','hull'],'min':[15,-30,0.5],'max':[19,-24,9.5]}])
dump('c_fit',refs,[{'type':'panel','system':'shield','center':[15.95,-6,4.9],'facing':[-1,0,0]},{'type':'statusPanel','panel':'lifeSupport','room':'loungeVoid','center':[15.95,2,6],'facing':[-1,0,0]}])
dump('c_norefs',{},[{'type':'panel','system':'sensor','center':[15.95,-6,4.9],'facing':[-1,0,0]}])
dump('c_path',refs,[door,{'type':'walkPath','from':[9,-17,2.14],'to':[0,-17,2.14]},{'type':'walkPath','from':[9,-9,2.14],'to':[0,-9,2.14]}])
dump('c_overlap',refs,[{'type':'door','walls':['lounge','quarters'],'min':[0,9,0.5],'max':[6,13,9.5]}])
dump('c_onmap',refs,[{'type':'window','walls':['bridge','hull'],'through':'x','min':[14,25,5],'max':[19,29,7]}])
b=R(bridge); b['expect']['min']=[0,0,0]; dump('c_stale',{'bridge':b},[])
dump('c_name',refs,[{'type':'berthName','berth':'bunk','center':[-15.95,-24,5],'facing':[1,0,0]}])
dump('c_all',refs,[door,{'type':'window','walls':['lounge','hull'],'through':'x','min':[14,-9,4],'max':[19,-5,8]},{'type':'hullDoor','walls':['quarters','hull'],'min':[15,-30,0.5],'max':[19,-24,9.5]},{'type':'window','walls':['bridge','hull'],'through':'x','min':[-19,16,4],'max':[-14,20,8]}])
