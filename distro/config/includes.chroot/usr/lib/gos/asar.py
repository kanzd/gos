#!/usr/bin/env python3
"""Minimal reader for Electron .asar archives: list or extract."""
import json, os, struct, sys

def header(f):
    f.seek(0)
    _, hsize, _, jlen = struct.unpack('<4I', f.read(16))
    return json.loads(f.read(jlen)), 8 + hsize

def walk(node, prefix=''):
    for name, n in node.get('files', {}).items():
        p = prefix + '/' + name
        if 'files' in n:
            yield from walk(n, p)
        else:
            yield p, n

def main():
    cmd, path = sys.argv[1], sys.argv[2]
    with open(path, 'rb') as f:
        h, base = header(f)
        for p, n in walk(h):
            if cmd == 'list':
                print(p, n.get('size', 0), 'UNPACKED' if n.get('unpacked') else '')
            elif cmd == 'extract':
                out = os.path.join(sys.argv[3], p.lstrip('/'))
                os.makedirs(os.path.dirname(out), exist_ok=True)
                if n.get('unpacked') or 'link' in n:
                    continue
                f.seek(base + int(n['offset']))
                with open(out, 'wb') as o:
                    o.write(f.read(n['size']))

main()
