import json,sys,subprocess,glob,os
sys.path=[p for p in sys.path if p]
exec(open('/tmp/s2b/area.py').read().split('for f in')[0])
env=dict(os.environ,HOME='/tmp/zzhome_new',QT_QPA_PLATFORM='offscreen',QT_HASH_SEED='0')
Z='/home/claude/os-build/bin/zzinspect'
def run(*a): return subprocess.run([Z]+list(a),cwd='/tmp/gdn',env=env,capture_output=True,timeout=300).stdout.decode('utf8','replace')
for name in sys.argv[1:]:
    soh=f'/tmp/s2b/x_{name}.SoH'
    run('mksoh',f'/home/claude/openshores-experimental/docs/ai/examples/{name}.json',soh)
    run('edit',soh)
    d=json.load(open('/tmp/edit/base.export'))
    op=[p for p in d['parts'] if p['type'] in('Window','Automatic Door','Hull Door','Door') or p.get('door')]
    ch=[{'op':'removeOpening','id':p['id'],'expect':{k:p[k] for k in('type','min','max')}} for p in op]
    f=f'/tmp/s2b/x_{name}.json'; json.dump({'format':'openshores-ai-import','version':1,'changes':ch},open(f,'w'))
    o=run('edit',soh,f)
    import re
    while True:
        m=re.search(r'refused: .*\(part (\d+)\) (is slanted|is not a plain|has no hole|shares)(.*)',o)
        if not m: break
        print('    skip',m.group(1),m.group(2)); ch=[c for c in ch if c['id']!=int(m.group(1))]
        if not ch: break
        json.dump({'format':'openshores-ai-import','version':1,'changes':ch},open(f,'w')); o=run('edit',soh,f)
    print(name,len(op),[l.strip() for l in o.splitlines() if 'refused' in l or 'changed=' in l])
    if ch and os.path.exists(f+'.after') and 'changed=' in o:
        for p in json.load(open(f+'.after'))['parts']:
            if p['type'] in('Room','Hull'):
                V=p['vertices']; L=[x-y for x,y in zip(p['max'],p['min'])]
                t=sum(area([V[k] for k in x['v']]) for x in p['faces']); b=2*(L[0]*L[1]+L[1]*L[2]+L[0]*L[2])
                print('   ',p['type'],p['id'],round(t,1),round(b,1))
