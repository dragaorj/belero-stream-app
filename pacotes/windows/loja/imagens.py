# Capturas da loja a partir das telas reais do app, em PNG. Uso: python imagens.py <pasta de saída>
# As telas ficam em site/img (outro repositório): t-<nome>@2.webp em português e t-<nome>-en@2.webp em inglês.
import pathlib, sys
from PIL import Image
de = pathlib.Path(__file__).resolve().parents[3] / 'site/img'; sai = pathlib.Path(sys.argv[1])
NOMES = 'inicio completo-v webcam som painel deck bot gravacao temas intervalo'.split() # a loja aceita até 10
for lingua, fim in (('pt-BR', ''), ('en-US', '-en')):
    (sai / lingua).mkdir(parents=True, exist_ok=True)
    for i, n in enumerate(NOMES, 1):
        m = Image.open(de / f't-{n}{fim}@2.webp').convert('RGB'); m.thumbnail((2560, 2160), Image.LANCZOS)
        f = sai / lingua / f'{i:02}-{n}.png'; m.save(f, optimize=False); print(lingua, f.name, m.size, f.stat().st_size // 1024, 'KB')
