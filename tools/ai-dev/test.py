#!/usr/bin/env python3
"""Checks the AI importer with zzinspect. Usage: python3 -I tools/ai-dev/test.py [build-dir]
Works in a temporary directory; nothing in the repository is written."""
import copy, glob, json, os, shutil, subprocess, sys, tempfile

repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
build = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, 'build', 'ai-dev'))
work = tempfile.mkdtemp(prefix='ai-dev-')
shutil.copy(os.path.join(repo, 'resources', 'runtime', 'client', 'GD'), work)
env = dict(os.environ, HOME=work, QT_QPA_PLATFORM='offscreen', QT_HASH_SEED='0')
failed = []


# Windows headers define these as macros, so they cannot be identifiers: the owner's MinGW build fails on them and
# the Linux build does not.
def windows_macro_names():
	import re
	banned = ['near', 'far', 'interface', 'small', 'IN', 'OUT', 'ERROR', 'DELETE', 'OPTIONAL', 'VOID', 'BOOL', 'BYTE',
			'WORD', 'DWORD', 'CALLBACK', 'PASCAL', 'NEAR', 'FAR']
	pattern = re.compile(r'(?<![\w.:>"])(' + '|'.join(banned) + r')\b(?!\s*[:(])')
	found = []
	for path in glob.glob(os.path.join(repo, 'src', 'lib', 'designer', 'ai', '*.cpp')) + glob.glob(os.path.join(repo, 'src', 'lib', 'designer', 'ai', '*.h')):
		text = open(path, encoding='utf8', errors='replace').read()
		text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
		for number, line in enumerate(text.split('\n'), 1):
			line = re.sub(r'//.*', '', line)
			line = re.sub(r'"(\\.|[^"\\])*"', '""', line)
			if pattern.search(line):
				found.append('%s:%d: %s' % (os.path.relpath(path, repo), number, line.strip()[:100]))
	return found

def run(*args):
	r = subprocess.run([os.path.join(build, 'bin', 'zzinspect')] + list(args), cwd=work, env=env,
			capture_output=True, timeout=600)
	return r.stdout.decode('utf8', 'replace')

def check(name, good, detail=''):
	print('ok  ' if good else 'FAIL', name, '' if good else detail)
	if not good:
		failed.append(name)

def save(name, data):
	path = os.path.join(work, name)
	with open(path, 'w') as f:
		json.dump(data, f)
	return path

check('no Windows macro names used as identifiers', not windows_macro_names(), '; '.join(windows_macro_names()))

def imports(name, data, refusal=None):
	path = save(name + '.json', data)
	line = ''.join(l for l in run('aiimport', path).splitlines() if 'ok=' in l)
	check(name, ('ok=1' in line) if refusal is None else ('ok=0' in line and refusal in line), line)
	return path + '.out'

examples = sorted(glob.glob(os.path.join(repo, 'docs', 'ai', 'examples', '*.json')))
for e in examples:
	imports('example-' + os.path.basename(e)[:-5], json.load(open(e)))

# Windows with an outline, in the wall between two rooms.
two = json.load(open(os.path.join(repo, 'docs', 'ai', 'examples', 'two-rooms-door.json')))
base = [p for p in two['parts'] if p['type'] in ('hull', 'room', 'roomVoid')]
octagon = [[3,0,4], [4,0,3], [6,0,3], [7,0,4], [7,0,6], [6,0,7], [4,0,7], [3,0,6]]
def window(corners, **more):
	return dict(two, parts=base + [dict(type='window', group='Aft', walls=['Aft', 'Fore'], corners=corners, **more)])
out = imports('window-octagon', window(octagon))
imports('window-reversed', window(octagon[::-1]))
imports('window-concave', window([[3,0,3], [7,0,3], [7,0,5], [5,0,5], [5,0,7], [3,0,7]]))
imports('window-crossed', window([octagon[0], octagon[2], octagon[1]] + octagon[3:]), 'crosses')
bent = copy.deepcopy(octagon); bent[3][1] = 0.4
imports('window-bent', window(bent), 'one plane')
imports('window-too-big', window([[x * 3, y, z] for x, y, z in octagon]), 'both walls')


# A tapered hull door: the outline shapes the door and its voids; a sloped bottom edge is refused.
hd = json.load(open(os.path.join(repo, 'docs', 'ai', 'examples', 'hull-door.json')))
for q in hd['parts']:
	if q['type'] == 'hullDoor':
		q.update(through='x', outline=[[-11, 0.5], [-5, 0.5], [-6.5, 8.5], [-9.5, 8.5]])
imports('hull-door-tapered', hd)
for q in hd['parts']:
	if q['type'] == 'hullDoor':
		q['outline'][1] = [-5, 1.5]
imports('hull-door-sloped-bottom', hd, 'level')
for q in hd['parts']:
	if q['type'] == 'hullDoor':
		q['outline'] = [[-11, 0.5], [-5, 0.5], [-4.5, 5], [-6, 8.5], [-10, 8.5], [-11.5, 5]]
imports('hull-door-six-corners', hd)
for q in hd['parts']:
	if q['type'] == 'hullDoor':
		q['outline'] = [[-11, 0.5], [-5, 0.5], [-5, 8.5], [-8, 6], [-11, 8.5]]
imports('hull-door-inward-corner', hd)
for q in hd['parts']:
	if q['type'] == 'hullDoor':
		q['outline'] = [[-11, 0.5], [-5, 0.5], [-11, 8.5], [-5, 8.5]]
imports('hull-door-crossed', hd, 'crosses')


# A hull door cut into a curved wall: the cut must succeed every time, and leave no quad that is drawn outside its outline.
import math
def curved_hull(n=12, amp=0.2):
	verts, index, tris = [], {}, []
	def vid(i, j, k):
		if (i, j, k) not in index:
			x, y, z = -10 + 20 * i / n, -17 + 34 * j / n, 11 * k / n
			if i == n and 0 < j < n and 0 < k < n:
				x += amp * math.cos(math.pi * y / 34) * math.sin(math.pi * z / 11)
			index[(i, j, k)] = len(verts)
			verts.append([round(x, 5), round(y, 5), round(z, 5)])
		return index[(i, j, k)]
	for u in range(n):
		for v in range(n):
			for side in (0, n):
				for q in ((vid(side, u, v), vid(side, u+1, v), vid(side, u+1, v+1), vid(side, u, v+1)),
						(vid(u, side, v), vid(u+1, side, v), vid(u+1, side, v+1), vid(u, side, v+1)),
						(vid(u, v, side), vid(u+1, v, side), vid(u+1, v+1, side), vid(u, v+1, side))):
					tris += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
	faces = []
	for t in tris:
		a, b, c = [verts[i] for i in t]
		nrm = [(b[1]-a[1])*(c[2]-a[2])-(b[2]-a[2])*(c[1]-a[1]), (b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2]),
				(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])]
		mid = [(a[i]+b[i]+c[i])/3 - (0, 0, 5.5)[i] for i in range(3)]
		faces.append({'v': t if sum(nrm[i]*mid[i] for i in range(3)) <= 0 else [t[0], t[2], t[1]], 'texture': 0})
	return verts, faces

def not_convex_quads(path):
	bad = 0
	for p in json.load(open(path))['parts']:
		for f in p.get('faces', []):
			if len(f['v']) != 4:
				continue
			c = [p['vertices'][i] for i in f['v']]
			sub = lambda a, b: [a[i]-b[i] for i in range(3)]
			cr = lambda a, b: [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]
			nrm = [0, 0, 0]
			for k in range(4):
				nrm = [nrm[i] + cr(c[k], c[(k+1)%4])[i] for i in range(3)]
			ok = sum(x*x for x in nrm) ** .5 > 1e-6 and all(
					sum(cr(sub(c[(k+1)%4], c[k]), sub(c[(k+2)%4], c[(k+1)%4]))[i] * nrm[i] for i in range(3)) > 0 for k in range(4))
			bad += not ok
	return bad

curved = json.load(open(os.path.join(repo, 'docs', 'ai', 'examples', 'hull-door.json')))
for q in curved['parts']:
	if q['type'] == 'hull':
		q['vertices'], q['faces'] = curved_hull()
	if q['type'] == 'hullDoor':
		q.update(through='x', outline=[[-11, 0.5], [-5, 0.5], [-4.5, 5], [-6, 8.5], [-10, 8.5], [-11.5, 5]])
for attempt in range(6):	# The designer's cut fell out differently from one run to the next here.
	made = imports('hull-door-curved-wall-%d' % attempt, curved)
	check('hull-door-curved-wall-%d has no quad drawn outside its outline' % attempt,
			os.path.exists(made) and not_convex_quads(made) == 0)

# Cut parts copied from an export go back in.
if os.path.exists(out):
	names = {'Hull': 'hull', 'Room': 'room', 'Window': 'windowPane'}
	parts = []
	for p in json.load(open(out))['parts']:
		if p['type'] in names:
			q = dict(type=names[p['type']], asExported=True, vertices=p['vertices'],
					faces=[{k: f[k] for k in ('v', 'texture', 'paint') if k in f} for f in p['faces']])
			if q['type'] == 'hull':
				q['open'] = True
			if q['type'] == 'windowPane':
				q['oneSided'] = True
			parts.append(q)
	again = dict(two, parts=parts)
	imports('as-exported', again)
	closed = copy.deepcopy(again)
	for q in closed['parts']:
		q.pop('open', None)
	# This hull has no hole (the window is between rooms), so it imports closed too.
	imports('as-exported-closed-hull', closed)

# A window cut into walls already in a design, with Undo and Redo.
plain = save('plain.json', dict(two, parts=base))
run('edit', plain)
exported = json.load(open(os.path.join(work, 'base.export')))
rooms = sorted((p for p in exported['parts'] if p['type'] == 'Room'), key=lambda p: p['min'][1])
refs = {n: dict(id=p['id'], expect={k: p[k] for k in ('type', 'min', 'max')}) for n, p in zip(('Aft', 'Fore'), rooms)}
change = save('existing.json', dict(format='openshores-ai-import', version=1, refs=refs, parts=window(octagon)['parts'][-1:]))
o = run('edit', plain, change)
check('window-in-existing-walls', 'changed=1 predicted=1 undo=1 redo=1 undo2=1' in o, o[-600:])

# Who and what a room void reaches: set on a new void, read back from the export, and changed on an existing one.
def void_of(path, gname='Aft'):
	return [q for q in json.load(open(path))['parts'] if q['type'] == 'Room Void'][0]
vt = json.loads(json.dumps(two))
for q in vt['parts']:
	if q['type'] == 'roomVoid':
		q.update(holdAccess='pharmacy', personnelAccess=['crew', 'command'])
		break
v = void_of(imports('void-access-new', vt))
check('void-access-read-back', v.get('holdAccess') == 'pharmacy' and sorted(v.get('personnelAccess')) == ['crew', 'officers'], str(v.get('holdAccess')) + str(v.get('personnelAccess')))
vt['parts'][[i for i, q in enumerate(vt['parts']) if q['type'] == 'roomVoid'][0]]['holdAccess'] = 'tavern'
imports('void-access-bad-hold', vt, refusal='holdAccess')
vt['parts'][[i for i, q in enumerate(vt['parts']) if q['type'] == 'roomVoid'][0]].update(holdAccess='bar', personnelAccess='visitors')
imports('void-access-bad-personnel', vt, refusal='personnelAccess')
run('edit', plain)
exported = json.load(open(os.path.join(work, 'base.export')))
vd = sorted((p for p in exported['parts'] if p['type'] == 'Room Void'), key=lambda p: p['id'])[0]
check('void-export-defaults', vd.get('holdAccess') == 'inaccessible' and vd.get('personnelAccess') == 'everyone', str(vd.get('holdAccess')))
sv = save('void-set.json', dict(format='openshores-ai-import', version=1, changes=[dict(op='setVoid', id=vd['id'],
		expect={k: vd[k] for k in ('type', 'min', 'max')}, holdAccess='Fuel Coupling', personnelAccess=['troops', 'passengers'],
		gravity='zero')]))
o = run('edit', plain, sv)
check('void-set', 'changed=1 predicted=1 undo=1 redo=1' in o, o[-600:])
after = json.load(open(os.path.join(work, 'void-set.json.after')))
va = [p for p in after['parts'] if p['id'] == vd['id']][0]
check('void-set-result', va['holdAccess'] == 'fuelCoupling' and sorted(va['personnelAccess']) == ['passengers', 'troops'] and va['gravity'] == 'zero', str(va))
hullid = [p for p in exported['parts'] if p['type'] == 'Hull'][0]
bad = save('void-set-bad.json', dict(format='openshores-ai-import', version=1, changes=[dict(op='setVoid', id=hullid['id'],
		expect={k: hullid[k] for k in ('type', 'min', 'max')}, holdAccess='bar')]))
o = run('edit', plain, bad)
check('void-set-not-a-void', 'room void' in o and 'refused' in o, o[-300:])

# A room void can be widened by replacing its shape; it keeps its id and what is linked to it.
voids = sorted((p for p in exported['parts'] if p['type'] == 'Room Void'), key=lambda p: p['id'])
vd = voids[0]
wide = [[x + (2.0 if x > (vd['min'][0] + vd['max'][0]) / 2 else 0), y, z] for x, y, z in vd['vertices']]
vchange = save('void-widen.json', dict(format='openshores-ai-import', version=1, changes=[dict(op='replace', id=vd['id'],
		expect={k: vd[k] for k in ('type', 'min', 'max')},
		shape=dict(asExported=True, vertices=wide, faces=[dict(v=f['v']) for f in vd['faces']]))]))
o = run('edit', plain, vchange)
check('room-void-widened', 'changed=1 predicted=1 undo=1 redo=1' in o, o[-600:])

# Widening a room void that a door passes through: the door is linked to the void, not set in it.
for name in ('two-rooms-door.json', 'hull-door.json'):
	soh = os.path.join(work, 'v.SoH')
	run('mksoh', os.path.join(repo, 'docs', 'ai', 'examples', name), soh)
	run('edit', soh)
	dd = json.load(open(os.path.join(work, 'base.export')))
	dv = sorted((p for p in dd['parts'] if p['type'] == 'Room Void'), key=lambda p: p['id'])
	check('door-void-exists ' + name, bool(dv) and any(p['type'] in ('Automatic Door', 'Hull Door', 'Door') or p.get('door') for p in dd['parts']), name)
	for q in dv:
		c = [(q['min'][i] + q['max'][i]) / 2 for i in range(3)]
		w = [[v + (1.0 if v > c[i] else -1.0) for i, v in enumerate(vv)] for vv in q['vertices']]
		f = save('door-void-widen.json', dict(format='openshores-ai-import', version=1, changes=[dict(op='replace', id=q['id'],
				expect={k: q[k] for k in ('type', 'min', 'max')},
				shape=dict(asExported=True, vertices=w, faces=[dict(v=g['v']) for g in q['faces']]))]))
		o = run('edit', soh, f)
		check('door-void-widened %s %d' % (name, q['id']), 'closes the opening' not in o and 'changed=1' in o, o[-300:])
	os.remove(soh)

# The same when the door sits in the void's own box (as a void drawn to the door's size), widened along y.
dj = json.load(open(os.path.join(repo, 'docs', 'ai', 'examples', 'two-rooms-door.json')))
tv = json.loads(json.dumps([q for q in dj['parts'] if q['type'] == 'roomVoid'][1]))
lo, hi = [-3, -0.5, 0.5], [3, 0.5, 8.5]
src = tv['vertices']
slo = [min(v[i] for v in src) for i in range(3)]
shi = [max(v[i] for v in src) for i in range(3)]
tv['vertices'] = [[lo[i] if v[i] == slo[i] else hi[i] for i in range(3)] for v in src]
dj['parts'].append(tv)
dsoh = os.path.join(work, 'dv.SoH')
run('mksoh', save('door-in-void.json', dj), dsoh)
run('edit', dsoh)
dd = json.load(open(os.path.join(work, 'base.export')))
big = sorted((p for p in dd['parts'] if p['type'] == 'Room Void'), key=lambda p: p['id'])[-1]
w = [[x, y + (1.0 if y > 0 else -1.0), z] for x, y, z in big['vertices']]
f = save('door-in-void-widen.json', dict(format='openshores-ai-import', version=1, changes=[dict(op='replace', id=big['id'],
		expect={k: big[k] for k in ('type', 'min', 'max')},
		shape=dict(asExported=True, vertices=w, faces=[dict(v=g['v']) for g in big['faces']]))]))
o = run('edit', dsoh, f)
check('void-around-door-widened', 'closes the opening' not in o and 'changed=1' in o, o[-300:])
os.remove(dsoh)

# An opening removal over the examples. Some refusals are expected (slanted and shaped windows); read the list.
# A tilted turret: the base swivels about "axis", the gun elevates toward it; without it nothing changes.
tship = json.load(open(os.path.join(repo, 'docs', 'ai', 'examples', 'turret-ship.json')))
def tilted(**extra):
	t = json.loads(json.dumps(tship))
	for q in t['parts']:
		if q.get('type') == 'turret':
			q.update(extra)
	return t
def turret_of(path):
	return [q['turret'] for q in json.load(open(path))['parts'] if 'turret' in q][0]
t = turret_of(imports('turret-plain', tilted()))
check('turret-plain keeps the upright axis', t['baseAxis'] == [0, 0, 1] and t['muzzleDirection'] == [0, 1, 0], str(t))
t = turret_of(imports('turret-slope', tilted(axis=[0, -0.5, 0.866])))
check('turret-slope tilts the axis and the aim', abs(t['baseAxis'][1] + 0.5) < 0.01 and abs(t['muzzleDirection'][2] - 0.5) < 0.01, str(t))
t = turret_of(imports('turret-under', tilted(axis=[0, 0, -1])))
check('turret-under hangs the turret', t['baseAxis'] == [0, 0, -1] and t['gunAxis'] == [-1, 0, 0], str(t))
imports('turret-axis-along-aim', tilted(axis=[0, 1, 0]), refusal='along its "axis"')

print('\nremoveOpening over examples:')
for e in examples:
	soh = os.path.join(work, 'x.SoH')
	run('mksoh', e, soh)
	if not os.path.exists(soh):
		continue
	run('edit', soh)
	d = json.load(open(os.path.join(work, 'base.export')))
	found = [p for p in d['parts'] if p['type'] in ('Window', 'Automatic Door', 'Hull Door', 'Door') or p.get('door')]
	if found:
		f = save('open-' + os.path.basename(e), dict(format='openshores-ai-import', version=1, changes=[
				dict(op='removeOpening', id=p['id'], expect={k: p[k] for k in ('type', 'min', 'max')}) for p in found]))
		o = run('edit', soh, f)
		print(' ', os.path.basename(e), len(found), [l.strip()[:110] for l in o.splitlines() if 'refused' in l or 'changed=' in l])
	os.remove(soh)

print('\n%d failed %s (working files in %s)' % (len(failed), failed, work))
sys.exit(1 if failed else 0)
