# Confere os limites de letras dos textos da loja.
import pathlib, re, sys
t = (pathlib.Path(__file__).parent / 'textos.md').read_text('utf-8'); erro = 0
MAX = {'Nome': 256, 'Descrição curta': 1000, 'Descrição': 10000}
def ve(ok, m):
    global erro; erro += not ok; print('ok  ' if ok else 'ERRO', m)
for lingua, corpo in re.findall(r'^## (\S+)\n(.*?)(?=^## |\Z)', t, re.S | re.M):
    for nome, x in re.findall(r'^### ([^\n]+)\n(.*?)(?=^### |\Z)', corpo, re.S | re.M):
        x = x.strip(); itens = [i[2:] for i in x.splitlines() if i.startswith('- ')]
        if nome == 'Recursos': ve(len(itens) <= 20 and max(map(len, itens)) <= 200, f'{lingua} {nome}: {len(itens)} itens, o maior com {max(map(len, itens))}')
        elif nome == 'Palavras de busca':
            n = sum(len(i.split()) for i in itens); ve(len(itens) <= 7 and max(map(len, itens)) <= 40 and n <= 21, f'{lingua} {nome}: {len(itens)} termos, {n} palavras')
        else: ve(0 < len(x) <= MAX[nome], f'{lingua} {nome}: {len(x)} de {MAX[nome]}')
sys.exit(erro > 0)
