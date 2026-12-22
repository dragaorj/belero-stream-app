"""Monta o "Belero Stream.app": o programa, só as peças do OBS que ele usa e as bibliotecas do Homebrew.
NÃO TESTADO em Mac: a lógica foi conferida com ferramentas de mentira (testa.py).
Uso: python3 monta.py <programa> <OBS.app> <pasta do Homebrew> <versão> <saída .app, nova>"""
import pathlib, plistlib, re, shutil, subprocess, sys, tempfile

P = pathlib.Path
AQUI = P(__file__).resolve().parent
RAIZ = AQUI.parents[1]
# As mesmas que src/engine.cpp e src/porta/motor.cpp abrem. O obs-browser fica de fora: precisa do Qt e da janela do OBS.
PLUGINS = 'mac-capture mac-avcapture mac-videotoolbox obs-x264 obs-ffmpeg obs-outputs rtmp-services obs-filters image-source'.split()
SE_HOUVER = 'coreaudio-encoder obs-transitions mac-avcapture-legacy'.split()
# Abertas com dlopen (gdip.cpp, imagens_px.cpp): não aparecem no programa e precisam manter o nome.
ABERTAS = 'libfontconfig.1.dylib libharfbuzz.0.dylib librsvg-2.2.dylib libwebpdemux.2.dylib'.split()

def roda(*a): return subprocess.run([str(x) for x in a], check=True, stdout=subprocess.PIPE, text=True).stdout
def para(t): sys.exit('monta.py: ' + t)

def pede(f):
    """[(caminho pedido, pode faltar)], sem o nome da própria biblioteca nem as do sistema."""
    eu = roda('otool', '-D', f).split('\n')[1:]
    v = []
    for l in roda('otool', '-L', f).splitlines():
        m = re.match(r'\s+(\S.*?) \((.*)\)$', l)
        if m and m[1] not in eu and not m[1].startswith(('/usr/lib/', '/System/')) and (m[1], ', weak' in m[2]) not in v: v.append((m[1], ', weak' in m[2]))
    return v

def bundle(d):
    """O programa de dentro de um .framework ou .plugin."""
    n = d.name.rsplit('.', 1)[0]
    f = d / 'Versions/A' / n if d.suffix == '.framework' else d / 'Contents/MacOS' / n
    return f if f.exists() else para(f'{d.name} sem o programa {n}')

def main():
    prog, obs, brew, versao, app = P(sys.argv[1]), P(sys.argv[2]), P(sys.argv[3]).resolve(), sys.argv[4], P(sys.argv[5])
    if app.exists(): para(f'{app} já existe')
    C, O = app / 'Contents', obs / 'Contents'
    fw = C / 'Frameworks'
    for d in ('MacOS', 'Frameworks', 'PlugIns', 'Resources/licencas'): (C / d).mkdir(parents=True)
    exe = C / 'MacOS/Belero Stream'
    shutil.copy(prog, exe); exe.chmod(0o755)
    mux = C / 'MacOS/obs-ffmpeg-mux' # quem grava os vídeos; o libobs procura ao lado do programa
    shutil.copy(O / 'MacOS/obs-ffmpeg-mux', mux)

    # ---------- motor ----------
    olha = [mux]
    for n in PLUGINS + SE_HOUVER:
        de = O / f'PlugIns/{n}.plugin'
        if not de.exists():
            if n in SE_HOUVER: continue
            para(f'o OBS não trouxe o plugin {n}. Ele tem: ' + ' '.join(sorted(x.name for x in (O / 'PlugIns').iterdir())))
        shutil.copytree(de, C / 'PlugIns' / de.name, symlinks=True)
        olha.append(bundle(C / 'PlugIns' / de.name))
    def do_obs(nome):
        """Traz uma peça da pasta Frameworks do OBS e devolve o arquivo para olhar o que ela pede (True: já veio)."""
        topo = P(nome).parts[0]
        if not (O / 'Frameworks' / topo).exists(): return None
        if (fw / topo).exists(): return True
        if topo.endswith('.framework'):
            shutil.copytree(O / 'Frameworks' / topo, fw / topo, symlinks=True)
            return bundle(fw / topo)
        shutil.copy(O / 'Frameworks' / topo, fw / topo)
        return fw / topo
    for n in ('libobs.framework', 'libobs-opengl.dylib'): olha.append(do_obs(n) or para(f'o OBS não trouxe {n}'))
    while olha:
        f = olha.pop()
        for q, falta in pede(f):
            r = do_obs(re.sub(r'^(@rpath|@loader_path(/\.\.)*(/Frameworks)?|@executable_path/\.\./Frameworks)/', '', q)) if q.startswith('@') else None
            if r is None and not falta: para(f'{f.name} pede {q}, que não está no OBS')
            if r not in (None, True): olha.append(r)

    # ---------- Homebrew ----------
    nomes, casas, fila = {}, set(), []
    def acha(q, de):
        r = re.sub(r'^@(rpath|loader_path|executable_path)/', '', q)
        for x in [P(q)] if q.startswith('/') else [de.parent / r, brew / 'lib' / P(r).name]:
            if x.exists(): return x.resolve()
    def leva(real, nome):
        if real not in nomes:
            if (fw / nome).exists():
                if nome in ABERTAS: para(f'{nome} existe no OBS e no Homebrew: o app abriria a errada')
                nome = 'belero-' + nome
            nomes[real] = nome
            shutil.copy(real, fw / nome); (fw / nome).chmod(0o644)
            fila.append((real, fw / nome))
            casas.update(p for p in real.parents if p.parent.parent.name == 'Cellar')
        return nomes[real]
    for n in ABERTAS: leva(acha('@rpath/' + n, brew / 'lib/x') or para(f'falta {n} no Homebrew'), n)
    def troca(real, f):
        a = []
        for q, falta in pede(f):
            if f == exe and q.startswith('@rpath/libobs.framework/'): continue
            r = acha(q, real)
            if not r:
                if falta: continue
                para(f'{f.name} pede {q}, que não achei')
            a += ['-change', q, '@rpath/' + leva(r, P(q).name)]
        if f != exe: a += ['-id', '@rpath/' + f.name]
        else:
            for r in re.findall(r'cmd LC_RPATH\n.*\n\s+path (.*) \(offset', roda('otool', '-l', f)): a += ['-delete_rpath', r]
            a += ['-add_rpath', '@executable_path/../Frameworks']
        roda('install_name_tool', *a, f)
    troca(prog, exe)
    while fila: troca(*fila.pop())

    # ---------- textos, ícone e licenças ----------
    with tempfile.TemporaryDirectory() as t:
        icones = P(t) / 'belero.iconset'; icones.mkdir()
        for n in (16, 32, 128, 256, 512):
            shutil.copy(RAIZ / f'pacotes/icones/{n}.png', icones / f'icon_{n}x{n}.png')
            shutil.copy(RAIZ / f'pacotes/icones/{n * 2}.png', icones / f'icon_{n}x{n}@2x.png')
        roda('iconutil', '-c', 'icns', '-o', C / 'Resources/belero.icns', icones)
    for d in AQUI.glob('*.lproj'): shutil.copytree(d, C / 'Resources' / d.name)
    lic = C / 'Resources/licencas'
    for n in ('LICENCAS.md', 'assets/GPL-2.0.txt', 'assets/GPL-3.0.txt', 'assets/OFL-1.1.txt', 'assets/licencas-terceiros.txt', 'assets/icones/LICENSE-phosphor.txt'): shutil.copy(RAIZ / n, lic)
    for p in sorted(casas):
        fs = [f for f in p.iterdir() if f.is_file() and re.match(r'(LICEN[SC]E|COPYING|COPYRIGHT|NOTICE)', f.name, re.I)]
        if not fs and p.parent.name == 'glib': # LGPL 2.1, mas o Homebrew não guarda o texto; o do Cairo é o mesmo
            fs = [f for c in casas for f in c.glob('COPYING-LGPL-2.1')][:1]
        if not fs: para(f'sem arquivo de licença em {p}')
        d = lic / 'homebrew' / f'{p.parent.name}-{p.name}'; d.mkdir(parents=True)
        for f in fs: shutil.copy(f, d)

    # ---------- o macOS mais antigo que serve para todas as peças ----------
    binarios = [exe, mux] + [f for f in fw.iterdir() if f.suffix == '.dylib' and not f.is_symlink()] + [bundle(d) for d in [*fw.glob('*.framework'), *(C / 'PlugIns').glob('*.plugin')]]
    minimo = (11, 0)
    for f in binarios:
        for a, b in re.findall(r'^\s+minos (\S+)|LC_VERSION_MIN_MACOSX\n.*\n\s+version (\S+)', roda('otool', '-l', f), re.M):
            minimo = max(minimo, tuple(map(int, (a or b).split('.')[:2])))
        for q, falta in pede(f):
            if not falta and not q.startswith('@'): para(f'{f.name} ainda depende de {q}')
    info = plistlib.loads((AQUI / 'Info.plist').read_bytes())
    info.update(CFBundleShortVersionString=versao, CFBundleVersion=versao, LSMinimumSystemVersion='.'.join(map(str, minimo)))
    (C / 'Info.plist').write_bytes(plistlib.dumps(info, sort_keys=False))

    # ---------- assinatura sem conta da Apple, de dentro para fora ----------
    for f in [f for f in binarios if f.suffix == '.dylib' or f == mux] + [*fw.glob('*.framework'), *(C / 'PlugIns').glob('*.plugin'), app]:
        roda('codesign', '--force', '--sign', '-', '--timestamp=none', f)
    roda('codesign', '--verify', '--deep', '--strict', app)
    print(f'{app.name}: macOS {info["LSMinimumSystemVersion"]} ou mais novo, {len(binarios)} programas e bibliotecas')

if __name__ == '__main__': main()
