import json,sys
def area(pts):
    s=[0,0,0]
    for i in range(1,len(pts)-1):
        a=[pts[i][k]-pts[0][k] for k in range(3)];b=[pts[i+1][k]-pts[0][k] for k in range(3)]
        c=[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
        s=[s[k]+c[k] for k in range(3)]
    return sum(x*x for x in s)**.5/2
for f in sys.argv[1:]:
    d=json.load(open(f)); print(f)
    for p in d['parts']:
        if p['type'] in('Room','Hull'):
            print('  ',p['id'],p['min'],p['max'],round(sum(area([p['vertices'][k] for k in x['v']]) for x in p['faces']),1))
