#!/usr/bin/env python3
"""Imprime o Depends de um programa, com a versão mínima de cada biblioteca.

É a conta do dpkg-shlibdeps, sem precisar do dpkg-dev: olha as funções que o programa usa e, nos arquivos
.symbols e .shlibs dos pacotes instalados, desde que versão cada uma existe. Uso: dependencias.py <programa>"""
import os, re, subprocess, sys

# Abertas com dlopen (src/porta): não aparecem no programa. Sem estas o app perde texto, internet, música ou figuras.
ABERTAS = 'libcurl.so.4 libfontconfig.so.1 libharfbuzz.so.0 libdbus-1.so.3 librsvg-2.so.2'.split()

def roda(*a): return subprocess.run(a, check=True, capture_output=True, text=True, env={**os.environ, 'LC_ALL': 'C'}).stdout

def pacote(so):
    m = re.search(r'^\s+%s \(.*x86-64.*\) => (\S+)' % re.escape(so), CACHE, re.M) or re.search(r'^\s+%s \(.*\) => (\S+)' % re.escape(so), CACHE, re.M)
    if not m: sys.exit(f'não achei {so} neste computador')
    for f in (m[1], os.path.realpath(m[1]), '/usr' + m[1]):
        r = subprocess.run(['dpkg', '-S', f], capture_output=True, text=True)
        if not r.returncode: return r.stdout.split(': ')[0].split(',')[0].strip()
    sys.exit(f'nenhum pacote tem {m[1]}')

def info(pac, tipo):
    for n in (pac, pac.split(':')[0]):
        f = f'/var/lib/dpkg/info/{n}.{tipo}'
        if os.path.exists(f): return open(f, encoding='utf-8').read().splitlines()
    return []

def modelos(pac, so):
    """[(modelo, {símbolo: (versão, índice do modelo)})] do bloco desta biblioteca."""
    mods, simb, dentro = [], {}, False
    for l in info(pac, 'symbols'):
        if l[:1] not in (' ', '|', '*', ''):
            if dentro: break
            if l.split()[0] == so: dentro = True; mods.append(l.split(None, 1)[1])
        elif dentro and l.startswith('|'): mods.append(l[1:].strip())
        elif dentro and l.startswith(' '):
            nome, *r = l.split()
            simb[nome.split('|')[-1]] = (r[0], int(r[1]) if len(r) > 1 else 0)
    return mods, simb

def maior(a, b): return b if not a or not subprocess.run(['dpkg', '--compare-versions', b, 'gt', a]).returncode else a

prog = sys.argv[1]
CACHE = roda('ldconfig', '-p')
usa = set(re.findall(r'NEEDED\s+(\S+)', roda('objdump', '-p', prog)))
pede = set()
for l in roda('objdump', '-T', prog).splitlines():
    if '*UND*' not in l: continue
    r = l.split('*UND*')[1].split()
    pede.add((r[-1], next((x.strip('()') for x in r[1:-1] if not x.startswith('.')), 'Base')))
achou, saida = set(), {}
for so in sorted(usa):
    if so.startswith('ld-linux'): continue
    pac = pacote(so)
    mods, simb = modelos(pac, so)
    if not mods:
        for l in info(pac, 'shlibs'):
            r = l.split(None, 2)
            if len(r) == 3 and re.fullmatch(re.escape(r[0]) + r'(\.so\.%s|-%s\.so)' % ((re.escape(r[1]),) * 2), so): saida.setdefault(r[2], None); break
        else: saida.setdefault(pac.split(':')[0], None)
        continue
    saida.setdefault(mods[0], None)
    for n, v in pede:
        q = simb.get(f'{n}@{v}')
        if q: achou.add((n, v)); saida[mods[q[1]]] = maior(saida.get(mods[q[1]]), re.sub(r'-[^-]*~$|~$', '', q[0]))
lista = {}
for m, v in saida.items():
    for d in m.replace('#MINVER#', f'(>= {v})' if v and v != '0' else '').split(','):
        d = re.sub(r'\s+', ' ', d).strip()
        nome, _, w = d.partition(' (>= ')
        if nome not in lista or w and (not lista[nome] or maior(lista[nome], w[:-1]) == w[:-1]): lista[nome] = w[:-1]
sem = sorted(f'{n}@{v}' for n, v in pede - achou if v != 'Base')
if sem: print('sem dono:', *sem[:20], file=sys.stderr)
r = [f'{n} (>= {v})' if v else n for n, v in lista.items()]
r += [n for n in dict.fromkeys(pacote(s).split(':')[0] for s in ABERTAS) if n not in lista]
print(', '.join(sorted(r)))
