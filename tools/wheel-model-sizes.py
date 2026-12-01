"""Measure the weapon wheel's 3D models and write their sizes for the client.

The weapon wheel draws each weapon as its own interface model (WEAPONS.TXT's
InterfaceModel, the hand-held model the inventory screens show). The engine
cannot say how big a model is: GetModelAnimUserDims returns the collision box,
the same for every gun (see WeaponFX.cpp). So the sizes are measured here, once,
from the bind positions in the game's own files, and compiled in.

  python tools/wheel-model-sizes.py game

writes src/nolf1-modernizer/NOLF/ClientShellDLL/VRWheelSizes.h: per model file
(lower case, as WEAPONS.TXT names it), the bind-pose box in model units. Archives
are read in the engine's order, later ones overriding earlier ones.
"""
import os, re, sys, struct, importlib.util

HERE = os.path.dirname(os.path.abspath(__file__))

def load(name):
    spec = importlib.util.spec_from_file_location(name.replace('-', '_'), os.path.join(HERE, name + '.py'))
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m

rez = load('rez')
abc = load('abc')

def models_from_weapons(path):
    out = []
    for line in open(path, encoding='latin-1'):
        m = re.match(r'\s*InterfaceModel\s*=\s*"([^"]+)"', line)
        if m: out.append(m.group(1))
    return sorted(set(x.lower() for x in out))

def bind_box(path):
    _, _, H, pieces = abc.parse(path, verbose=False)
    lo = [1e9] * 3; hi = [-1e9] * 3
    for p in pieces:
        lods = p.get('lods') if isinstance(p, dict) else None
        lod = lods[0] if lods else p
        verts = lod['verts'] if isinstance(lod, dict) and 'verts' in lod else []
        for v in verts:
            loc = v['loc'] if isinstance(v, dict) else v
            for a in range(3):
                lo[a] = min(lo[a], loc[a]); hi[a] = max(hi[a], loc[a])
    return lo, hi

def main():
    game = sys.argv[1] if len(sys.argv) > 1 else 'game'
    weapons = os.path.join(HERE, '..', 'src', 'nolf1-modernizer', 'ASSETS', 'Attributes', 'WEAPONS.TXT')
    names = models_from_weapons(weapons)
    order = ['NOLF.REZ', 'NOLFGOTY.REZ', 'nolfu003.rez', 'MODERNIZER.REZ']
    archives = [rez.RezFile(os.path.join(game, a)) for a in order if os.path.exists(os.path.join(game, a))]
    tmp = os.path.join(os.environ.get('TEMP', '.'), 'wheel-model-sizes')
    os.makedirs(tmp, exist_ok=True)
    rows = []
    for n in names:
        key = rez.norm(n)
        src = None
        for a in archives:
            if key in a.files: src = a
        if not src:
            print('MISSING', n); continue
        out = os.path.join(tmp, os.path.basename(n))
        open(out, 'wb').write(src.read(key))
        lo, hi = bind_box(out)
        if lo[0] > hi[0]:
            print('NO VERTICES', n); continue
        rows.append((n, lo, hi))
        print('%-44s %7.2f %7.2f %7.2f .. %7.2f %7.2f %7.2f' % (n, *lo, *hi))
    h = os.path.join(HERE, '..', 'src', 'nolf1-modernizer', 'NOLF', 'ClientShellDLL', 'VRWheelSizes.h')
    with open(h, 'w', newline='\r\n') as f:
        f.write('// VRWheelSizes.h: the weapon wheel\'s interface models, their bind-pose boxes in model\n')
        f.write('// units, measured from the game\'s files by tools/wheel-model-sizes.py. Do not edit.\n')
        f.write('#pragma once\n\nstruct VRWheelSize { const char* szModel; float lo[3], hi[3]; };\n\n')
        f.write('static const VRWheelSize kVRWheelSizes[] =\n{\n')
        for n, lo, hi in rows:
            f.write('\t{ "%s", { %.3ff, %.3ff, %.3ff }, { %.3ff, %.3ff, %.3ff } },\n' % (n.replace('\\', '\\\\'), *lo, *hi))
        f.write('};\n')
    print('wrote', os.path.normpath(h), len(rows), 'models')

if __name__ == '__main__':
    main()
