# Monta o pacote (.msix) do Belero Stream para a Microsoft Store. Quem assina é a Microsoft, depois do envio.
# Uso: python loja.py <pasta feita pelo junta.py> <pasta de saída, nova> [--nome X --editor "CN=..." --mostra "Fyw"] [--so-pasta]
# Os três dados da conta vêm do Partner Center: Produto > Gerenciamento do produto > Identidade do produto.
# Sem eles sai um pacote de teste. Com --so-pasta ele para antes de comprimir (serve para registrar e testar neste PC).
import argparse, pathlib, re, shutil, subprocess, sys
from xml.sax.saxutils import escape, quoteattr
from PIL import Image
AQUI = pathlib.Path(__file__).resolve().parent; RAIZ = AQUI.parents[1]
a = argparse.ArgumentParser(); a.add_argument('junto', type=pathlib.Path); a.add_argument('sai', type=pathlib.Path)
a.add_argument('--nome', default='FYW.BeleroStream.Teste'); a.add_argument('--editor', default='CN=FYW Teste'); a.add_argument('--mostra', default='Fyw')
a.add_argument('--so-pasta', action='store_true'); o = a.parse_args()
if o.sai.exists(): sys.exit(f'{o.sai} já existe: escolha uma pasta nova')
if not (o.junto / 'motor/bin/64bit/obs.dll').exists(): sys.exit('a primeira pasta não foi feita pelo junta.py')
kits = sorted(pathlib.Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('10.*/x64/makeappx.exe'), key=lambda p: [int(x) for x in p.parts[-3].split('.')])
if not kits: sys.exit('falta o Windows SDK (makeappx.exe)')
kit = kits[-1].parent
def roda(*c):
    r = subprocess.run([str(x) for x in c], capture_output=True, text=True, errors='replace')
    if r.returncode: sys.exit(f'{pathlib.Path(c[0]).name} falhou:\n{(r.stdout + r.stderr)[-3000:]}')
    return r.stdout
versao = re.search(r'#define VERSAO_NUM (\d+),(\d+),(\d+),', (RAIZ / 'src/versao.h').read_text('utf-8')).groups()
if int(versao[0]) == 0 and 'Teste' not in o.nome: sys.exit('a loja não aceita versão que começa com 0: mude src/versao.h para 1.0.0')
versao = '.'.join(versao) + '.0' # o quarto número é da loja e fica em 0

P = o.sai / 'pacote'
shutil.copytree(o.junto, P)

# ---------- ícones: a marca solta, sem fundo, como no app instalado ----------
# O 1024.png é a marca verde numa bola preta. O verde de cada ponto diz quanto dele é marca; o resto some.
marca = Image.open(RAIZ / 'pacotes/icones/1024.png').convert('RGBA').getchannel('G')
caixa = marca.point(lambda v: 255 if v > 8 else 0).getbbox(); marca = marca.crop(caixa); m = max(marca.size)
alfa = Image.new('L', (m, m)); alfa.paste(marca, ((m - marca.width) // 2, (m - marca.height) // 2))
logo = Image.new('RGBA', (m, m), '#C0FF2C'); logo.putalpha(alfa)
IM = P / 'imagens'; IM.mkdir()
def icone(nome, w, h, lado):
    im = Image.new('RGBA', (w, h)); q = logo.resize((lado, lado), Image.LANCZOS)
    im.paste(q, ((w - lado) // 2, (h - lado) // 2)); im.save(IM / nome, optimize=True)
for e in (100, 125, 150, 200, 400):
    f = lambda n: int(n * e / 100 + .5)
    icone(f'Loja.scale-{e}.png', f(50), f(50), f(50))
    icone(f'Pequeno.scale-{e}.png', f(44), f(44), f(44))
    icone(f'Medio.scale-{e}.png', f(150), f(150), f(100))
    icone(f'Largo.scale-{e}.png', f(310), f(150), f(100))
for n in (16, 20, 24, 30, 32, 36, 40, 44, 48, 60, 64, 72, 80, 96, 256):
    for forma in ('', '_altform-unplated', '_altform-lightunplated'): icone(f'Pequeno.targetsize-{n}{forma}.png', n, n, n)

# ---------- ficha do pacote ----------
ficha = (AQUI / 'AppxManifest.xml').read_text('utf-8')
for k, v in (('@NOME@', quoteattr(o.nome)), ('@EDITOR@', quoteattr(o.editor)), ('@VERSAO@', quoteattr(versao)), ('@MOSTRA@', escape(o.mostra))): ficha = ficha.replace(k, v)
(P / 'AppxManifest.xml').write_text(ficha, 'utf-8')
cfg = o.sai / 'pri.xml'
roda(kit / 'makepri.exe', 'createconfig', '/cf', cfg, '/dq', 'pt-BR', '/pv', '10.0.0', '/o')
# Só as imagens e a ficha entram no índice: os textos do motor não são recursos do Windows.
base = o.sai / 'indice'; (base / 'imagens').mkdir(parents=True)
for f in IM.iterdir(): shutil.copy(f, base / 'imagens')
shutil.copy(P / 'AppxManifest.xml', base)
t = cfg.read_text('utf-8'); t = re.sub(r'\s*<packaging>.*?</packaging>', '', t, flags=re.S); cfg.write_text(t, 'utf-8')
roda(kit / 'makepri.exe', 'new', '/pr', base, '/cf', cfg, '/mn', P / 'AppxManifest.xml', '/of', P / 'resources.pri', '/o')
shutil.rmtree(base); cfg.unlink()
print('pasta pronta:', P)
if not o.so_pasta:
    m = o.sai / f'Belero-Stream-{versao}-x64.msix'
    roda(kit / 'makeappx.exe', 'pack', '/d', P, '/p', m, '/o')
    print('pacote pronto:', m, m.stat().st_size // 2**20, 'MB')
