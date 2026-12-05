#!/usr/bin/env python3
"""Builds the beta kit from the documentation, so the kit cannot drift from it.

Usage: python3 docs/ai/beta-kit/make-kit.py [output.zip]
       python3 docs/ai/beta-kit/make-kit.py --check

The first form writes the zip and the copy the designer carries in src/lib/designer/ai/kit. Run it after changing
anything the kit includes, and commit that copy. --check only reports whether the copy is current.
"""
import os
import sys
import zipfile

KIT = os.path.dirname(os.path.abspath(__file__))
DOCS = os.path.dirname(KIT)
BUILT_IN = os.path.join(os.path.dirname(os.path.dirname(DOCS)), 'src', 'lib', 'designer', 'ai', 'kit')

EXAMPLES = ['simple-hull', 'cockpit', 'two-rooms-door', 'hull-door', 'windows', 'custom-desk', 'engine-room',
		'bridge-ship', 'stage1-stations-ship', 'stage2-decks-ship', 'stage3-hangar-ship', 'stage4-fittings-ship']


def read(*path):
	with open(os.path.join(*path), encoding='utf-8') as f:
		return f.read()


def replace(text, old, new):
	# Fail loudly if the documentation has changed under us.
	if text.count(old) != 1:
		sys.exit('make-kit.py: expected exactly one "%s..." in the documentation' % old[:60])
	return text.replace(old, new)


def reference():
	formats = read(DOCS, 'README.md')
	start = formats.index('## Import format, version 1')
	formats = replace(formats[start:], 'See `build-notes.md` for cautions and finishing details a particular ship may need.\n', '')
	formats = replace(formats, ', as in `main`, which may leave the player below the floor', ', which may leave the player below the floor')
	editing = read(DOCS, 'editing.md')
	a = editing.index('This was tested on the Linux harness')
	b = editing.index('## Not yet possible')
	editing = editing[:a] + 'If the plain shape cannot be worked out reliably from the export, ask the person to make the change in the designer instead.\n\n' + editing[b:]
	head = ('# Reference\n\nContents: the import format, changing existing parts, the export format, and where stations go. '
			'Only some of the example files named here are included in `3-examples.md`: ' + ', '.join(EXAMPLES) + '.\n')
	return '\n\n'.join([head, formats, editing, read(DOCS, 'export-format.md'), read(DOCS, 'station-placement.md')])


def examples():
	out = ['# Examples\n\nEach block is a complete file that imports into an empty spacecraft. They show how to write files that work;\nthey are not designs or a style to copy.\n']
	for name in EXAMPLES:
		out.append('## examples/%s.json\n\n```json\n%s\n```\n' % (name, read(DOCS, 'examples', name + '.json').strip()))
	return '\n'.join(out)


def main():
	target = sys.argv[1] if len(sys.argv) > 1 else 'openshores-ai-beta-kit.zip'
	files = {
		'START-HERE.md': read(KIT, 'START-HERE.md'),
		'1-instructions.md': read(KIT, '1-instructions.md'),
		'2-reference.md': reference(),
		'3-examples.md': examples(),
	}
	if target == '--check':
		stale = [n for n, text in files.items()
				if not os.path.exists(os.path.join(BUILT_IN, n)) or read(BUILT_IN, n) != text]
		if stale:
			sys.exit('make-kit.py: the designer\'s copy is out of date: ' + ', '.join(stale))
		print('the designer\'s copy is current')
		return
	for name, text in files.items():
		with open(os.path.join(BUILT_IN, name), 'w', encoding='utf-8', newline='\n') as f:
			f.write(text)
	with zipfile.ZipFile(target, 'w', zipfile.ZIP_DEFLATED) as z:
		for name, text in files.items():
			z.writestr('openshores-ai-beta-kit/' + name, text)
			print('%7d characters  %s' % (len(text), name))
	print('wrote', target)


if __name__ == '__main__':
	main()
