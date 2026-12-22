"""Confere o monta.py sem Mac: um OBS.app e um Homebrew de mentira, e otool, codesign etc. falsos. Uso: python3 testa.py"""
import json, os, pathlib, plistlib, re, subprocess, sys, tempfile
AQUI = pathlib.Path(__file__).resolve().parent
FALSA = '''#!/usr/bin/env python3
import json, os, pathlib, sys
n, a = os.path.basename(sys.argv[0]), sys.argv[1:]
open(os.environ['DIARIO'], 'a').write(json.dumps([n] + a) + "\\n")
if n == 'iconutil': assert len(os.listdir(a[-1])) == 10; pathlib.Path(a[a.index('-o') + 1]).write_bytes(b'icns')
if n not in ('otool', 'install_name_tool'): sys.exit()
f = pathlib.Path(a[-1]); d = json.loads(f.read_text())
if n == 'otool':
    print(f'{f}:')
    if a[0] == '-D' and d['id']: print(d['id'])
    if a[0] == '-L':
        for q in ([d['id']] if d['id'] else []) + d['pede']: print('\\t' + q.replace('?', '') + ' (compatibility version 1.0.0, current version 1.0.0' + (', weak' if '?' in q else '') + ')')
    if a[0] == '-l':
        print('      cmd LC_BUILD_VERSION\\n  cmdsize 32\\n platform 1\\n    minos ' + d['min'])
        for r in d['rpath']: print('          cmd LC_RPATH\\n      cmdsize 48\\n         path ' + r + ' (offset 12)')
else:
    i = 0
    while i < len(a) - 1:
        if a[i] == '-change': assert a[i + 1] in d['pede'], a; d['pede'] = [a[i + 2] if q == a[i + 1] else q for q in d['pede']]; i += 3; continue
        if a[i] == '-id': d['id'] = a[i + 1]
        elif a[i] == '-delete_rpath': d['rpath'].remove(a[i + 1])
        elif a[i] == '-add_rpath': d['rpath'].append(a[i + 1])
        else: sys.exit('opção ' + a[i])
        i += 2
    f.write_text(json.dumps(d))
'''
sys.path.insert(0, str(AQUI)); import monta
with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t).resolve()
    def bin_(f, id=None, pede=(), min='13.0', rpath=()):
        f = t / f; f.parent.mkdir(parents=True, exist_ok=True); f.write_text(json.dumps(dict(id=id, pede=list(pede) + ['/usr/lib/libSystem.B.dylib'], min=min, rpath=list(rpath))))
    (t / 'bin').mkdir()
    for n in 'otool install_name_tool codesign iconutil'.split(): (t / 'bin' / n).write_text(FALSA, 'utf-8'); (t / 'bin' / n).chmod(0o755)
    O, OBS = 'OBS.app/Contents/', '@rpath/libobs.framework/Versions/A/libobs'
    bin_(O + 'MacOS/obs-ffmpeg-mux', None, ['@rpath/libavformat.62.dylib'])
    for n in monta.PLUGINS + ['obs-browser', 'obs-transitions']: bin_(O + f'PlugIns/{n}.plugin/Contents/MacOS/{n}', None, [OBS] + (['@rpath/libx264.dylib'] if n == 'obs-x264' else ['@rpath/QtCore.framework/Versions/A/QtCore'] if n == 'obs-browser' else ['?@rpath/libtalvez.dylib']))
    bin_(O + 'Frameworks/libobs.framework/Versions/A/libobs', OBS, ['@rpath/libavformat.62.dylib'])
    os.symlink('A', t / O / 'Frameworks/libobs.framework/Versions/Current'); os.symlink('Versions/Current/libobs', t / O / 'Frameworks/libobs.framework/libobs')
    bin_(O + 'Frameworks/QtCore.framework/Versions/A/QtCore', '@rpath/QtCore.framework/Versions/A/QtCore')
    for n, p in (('libobs-opengl.dylib', [OBS]), ('libavformat.62.dylib', ['@loader_path/libz9.dylib']), ('libz9.dylib', []), ('libx264.dylib', []), ('libpng16.16.dylib', []), ('libsobra.dylib', [])): bin_(O + 'Frameworks/' + n, '@rpath/' + n, p)
    H = f'{t}/brew'
    for d in ('opt', 'lib'): (t / 'brew' / d).mkdir(parents=True)
    def casa(nome, lib, pede=()):
        bin_(f'brew/Cellar/{nome}/1.0/lib/{lib}', f'{H}/opt/{nome}/lib/{lib}', pede, '15.0'); (t / f'brew/Cellar/{nome}/1.0/LICENSE').write_text(nome)
        os.symlink(f'../Cellar/{nome}/1.0', t / f'brew/opt/{nome}'); os.symlink(f'../Cellar/{nome}/1.0/lib/{lib}', t / f'brew/lib/{lib}')
        (t / f'brew/Cellar/{nome}/1.0/lib/{lib}').chmod(0o444)
    casa('libpng', 'libpng16.16.dylib'); casa('freetype', 'libfreetype.6.dylib', [f'{H}/opt/libpng/lib/libpng16.16.dylib'])
    casa('fontconfig', 'libfontconfig.1.dylib', [f'{H}/opt/freetype/lib/libfreetype.6.dylib']); casa('harfbuzz', 'libharfbuzz.0.dylib'); casa('librsvg', 'librsvg-2.2.dylib')
    casa('sharpyuv', 'libsharpyuv.0.dylib'); casa('webp', 'libwebpdemux.2.dylib', ['@rpath/libsharpyuv.0.dylib']); casa('sdl3', 'libSDL3.0.dylib')
    bin_('prog', None, [OBS, f'{H}/opt/sdl3/lib/libSDL3.0.dylib', f'{H}/opt/freetype/lib/libfreetype.6.dylib'], '15.0', [f'{t}/OBS.app/Contents/Frameworks'])
    env = {**os.environ, 'PATH': f'{t}/bin:' + os.environ['PATH'], 'DIARIO': f'{t}/diario'}
    def monta_(vez):
        app = t / f'sai{vez}/Belero Stream.app'; app.parent.mkdir()
        return app, subprocess.run([sys.executable, AQUI / 'monta.py', t / 'prog', t / 'OBS.app', t / 'brew', '1.2.3', app], env=env, capture_output=True, text=True)
    def le(app, f): return json.loads((app / 'Contents' / f).read_text())

    app, r = monta_(1); assert not r.returncode, r.stderr
    C = app / 'Contents'; fw = {x.name for x in (C / 'Frameworks').iterdir()}
    # Só o que se usa: nada de Qt, navegador nem libsobra.
    assert fw == {'libobs.framework', 'libobs-opengl.dylib', 'libavformat.62.dylib', 'libz9.dylib', 'libx264.dylib', 'libfontconfig.1.dylib', 'libharfbuzz.0.dylib', 'librsvg-2.2.dylib', 'libwebpdemux.2.dylib', 'libsharpyuv.0.dylib', 'libSDL3.0.dylib', 'libfreetype.6.dylib', 'libpng16.16.dylib'}, fw
    assert not (C / 'PlugIns/obs-browser.plugin').exists() and (C / 'PlugIns/obs-transitions.plugin').exists()
    e = le(app, 'MacOS/Belero Stream'); assert e['rpath'] == ['@executable_path/../Frameworks'] and e['pede'][:3] == [OBS, '@rpath/libSDL3.0.dylib', '@rpath/libfreetype.6.dylib'], e
    assert le(app, 'Frameworks/libfreetype.6.dylib')['pede'][0] == '@rpath/libpng16.16.dylib' and le(app, 'Frameworks/libwebpdemux.2.dylib')['pede'][0] == '@rpath/libsharpyuv.0.dylib'
    assert os.path.islink(C / 'Frameworks/libobs.framework/libobs')
    i = plistlib.loads((C / 'Info.plist').read_bytes()); assert i['LSMinimumSystemVersion'] == '15.0' and i['CFBundleVersion'] == '1.2.3'
    for l in ('en', 'pt-BR', 'pt-PT'): assert set(re.findall(r'^"(\w+)" = ".+";$', (C / f'Resources/{l}.lproj/InfoPlist.strings').read_text('utf-8'), re.M)) == {k for k in i if 'Usage' in k}
    assert len(list((C / 'Resources/licencas/homebrew').iterdir())) == 8
    assina = [x[-1] for x in map(json.loads, open(t / 'diario')) if x[0] == 'codesign']; assert assina[-1] == assina[-2] == str(app), assina[-3:]
    # Nome repetido no OBS e no Homebrew: as duas ficam.
    f = t / O / 'Frameworks/libavformat.62.dylib'; d = json.loads(f.read_text()); d['pede'].insert(0, '@rpath/libpng16.16.dylib'); f.write_text(json.dumps(d))
    app, r = monta_(2); assert not r.returncode, r.stderr
    assert le(app, 'Frameworks/libfreetype.6.dylib')['pede'][0] == '@rpath/belero-libpng16.16.dylib' and le(app, 'Frameworks/belero-libpng16.16.dylib')['id'] == '@rpath/belero-libpng16.16.dylib'
    # Peça do motor que falta: para com o motivo.
    (t / O / 'PlugIns/mac-capture.plugin').rename(t / 'fora'); app, r = monta_(3); assert r.returncode and 'mac-capture' in r.stderr
print('monta.py: tudo certo')
