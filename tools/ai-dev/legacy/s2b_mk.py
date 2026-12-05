import json
d=json.load(open('/tmp/s2b/base.export'));parts=d['parts']
def E(p): 
    e={'type':p['type']}
    if 'min' in p: e.update(min=p['min'],max=p['max'])
    return e
doors=[p for p in parts if p['type']=='Automatic Door']; wins=[p for p in parts if p['type']=='Window']
for p in doors+wins: print(p['id'],p['type'],p['min'],p['max'])
def pick(lst,f): return next(p for p in lst if f(p))
nd=pick(doors,lambda p:p['max'][0]>8); nw=pick(wins,lambda p:p['min'][0]>15); od=pick(doors,lambda p:p['min'][1]<-5 and p['max'][0]<5); fw=pick(wins,lambda p:p['min'][1]>30); bd=pick(doors,lambda p:p['max'][1]>5)
def ch(p): return {'op':'removeOpening','id':p['id'],'expect':E(p)}
def ref(t,x,y): 
    p=min((p for p in parts if p['type']==t),key=lambda p:abs((p['min'][1]+p['max'][1])/2-y)+abs((p['min'][0]+p['max'][0])/2-x))
    return {'id':p['id'],'expect':E(p)}
def save(n,**k): json.dump(dict(format='openshores-ai-import',version=1,**k),open(n+'.json','w'))
save('r_newdoor',changes=[ch(nd)])
save('r_newwin',changes=[ch(nw)])
save('r_frontwin',changes=[ch(fw)])
save('r_both',changes=[ch(nd),ch(nw)])
save('r_all',changes=[ch(p) for p in doors+wins])
save('r_notdoor',changes=[{'op':'removeOpening','id':ref('Room',0,0)['id'],'expect':ref('Room',0,0)['expect']}])
paths=[p for p in parts if p['type']=='Walk Path' and not p.get('associatedPart') and abs(p['max'][0]-9)<.1]
refs={'lounge':ref('Room',0,0),'quarters':ref('Room',0,-24)}
save('m_door',changes=[ch(nd)]+[{'op':'delete','id':p['id'],'expect':E(p)} for p in paths],refs=refs,parts=[{'type':'door','group':'Lounge','walls':['lounge','quarters'],'min':[-12,-15,0.5],'max':[-6,-11,9.5]},{'type':'walkPath','from':[0,-9,2.14],'to':[-9,-9,2.14]},{'type':'walkPath','from':[0,-17,2.14],'to':[-9,-17,2.14]}])
save('m_nudge',changes=[ch(nd)]+[{'op':'delete','id':p['id'],'expect':E(p)} for p in paths],refs=refs,parts=[{'type':'door','group':'Lounge','walls':['lounge','quarters'],'min':[7,-15,0.5],'max':[13,-11,9.5]},{'type':'walkPath','from':[0,-9,2.14],'to':[10,-9,2.14]},{'type':'walkPath','from':[0,-17,2.14],'to':[10,-17,2.14]}])
h=ref('Hull',0,0)
save('m_win',changes=[ch(nw)],refs={'lounge':refs['lounge'],'hull':h},parts=[{'type':'window','group':'Lounge','walls':['lounge','hull'],'through':'x','min':[14,-9,4],'max':[19,-5,8]}])
hp=pick(parts,lambda p:p['type']=='Hull')
def box(x,y,z,tex):
    v=[[a,b,c] for c in z for b in y for a in x]
    fs=[[1,3,2,0],[6,7,5,4],[4,5,1,0],[3,7,6,2],[2,6,4,0],[5,7,3,1]]
    return {'vertices':v,'faces':[{'v':f,'texture':tex} for f in fs]}
save('p_hullbad',changes=[{'op':'replace','id':hp['id'],'expect':E(hp),'shape':box([-20,20],[-36,36],[-2,24],0)}])
mesh=pick(parts,lambda p:p['type']=='Mesh')
mn,mx=mesh['min'],mesh['max']
save('p_mesh',changes=[{'op':'replace','id':mesh['id'],'expect':E(mesh),'shape':box([mn[0],mx[0]],[mn[1],mx[1]],[mn[2],mx[2]+0.5],2)}])

def vb(p,x=None,y=None,z=None): 
    return box(x or [p['min'][0],p['max'][0]],y or [p['min'][1],p['max'][1]],z or [p['min'][2],p['max'][2]],2)
save('p_meshwide',changes=[{'op':'replace','id':mesh['id'],'expect':E(mesh),'shape':vb(mesh,x=[mn[0]-0.5,mx[0]+0.5])}])
longer=box([-18,18],[-36,40],[-2,24],0)
save('p_hull',changes=[ch(fw),ch(nw),{'op':'replace','id':hp['id'],'expect':E(hp),'shape':longer}],refs={'hull':{'id':hp['id'],'expect':E(hp)},'lounge':ref('Room',0,0)},parts=[{'type':'window','group':'Lounge','walls':['lounge','hull'],'through':'x','min':[14,-9,4],'max':[19,-5,8]}])
save('p_hullwin',changes=[{'op':'replace','id':hp['id'],'expect':E(hp),'shape':longer}])

def out(s): 
    for f in s['faces']: f['v']=f['v'][::-1]
    return s
save('p_mesh',changes=[{'op':'replace','id':mesh['id'],'expect':E(mesh),'shape':out(vb(mesh,z=[mn[2],mx[2]+0.5]))}])
save('p_meshwide',changes=[{'op':'replace','id':mesh['id'],'expect':E(mesh),'shape':out(vb(mesh,x=[mn[0]-0.5,mx[0]+0.5]))}])
rm=next(p for p in parts if p['id']==ref('Room',0,23)['id'])
L=box([-16,16],[12,34],[0.5,11],2)
save('p_room',changes=[ch(fw),ch(bd),{'op':'replace','id':rm['id'],'expect':E(rm),'shape':L}])

shape=out(vb(mesh,x=[mn[0]-0.5,mx[0]+0.5]))
for f in shape['faces']: f['paint']='#8a2a2a'
final=json.load(open('m_door.json'))
final['changes']=[ch(nd),ch(nw)]+final['changes'][1:]+[{'op':'replace','id':mesh['id'],'expect':E(mesh),'shape':shape}]
final['refs']['hull']=h
final['parts'].insert(1,{'type':'window','group':'Lounge','walls':['lounge','hull'],'through':'x','min':[14,-5,3.5],'max':[19,-1,7.5]})
json.dump(final,open('stage2b-changes.json','w'),indent=1)
