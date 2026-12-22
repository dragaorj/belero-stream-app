# Escreve o texto do lançamento: as novidades desta versão, que estão em src/novidades.json, e depois o lancamento.md.
import json, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]
v = re.search(r'#define VERSAO "(.+?)"', (R / 'src/versao.h').read_text('utf-8'))[1]
n = next((x for x in json.loads((R / 'src/novidades.json').read_text('utf-8')) if x['v'] == v), None)
if not n: sys.exit(f'falta a versão {v} em src/novidades.json')
t = f"## {n['nome']['pt']}\n"
for k, nome in (('novo', 'Novo'), ('melhor', 'Melhorou'), ('corrigido', 'Corrigido')):
    if n.get(k): t += f'\n**{nome}**\n\n' + ''.join(f"- {i['pt']}\n" for i in n[k])
baixar = (R / '.github/pagina/lancamento.md').read_text('utf-8').replace('{v}', v)
if 'sem-mac' in sys.argv: baixar = re.sub(r'(?m)^- \*\*Mac:\*\*.*$', '- **Mac:** entra nesta página assim que o pacote ficar pronto.', baixar)
sys.stdout.buffer.write((t + '\n' + baixar).encode('utf-8'))
