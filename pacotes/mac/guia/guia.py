# Guia "Abrir no Mac pela primeira vez": figuras, PDF que vai dentro do .dmg e páginas do site (se a pasta site/ existir).
# Uso: python guia.py   (precisa do Pillow e do Edge ou Chrome; os textos dos botões são os que a Apple usa em support.apple.com/pt-br/102445)
import base64, html, pathlib, re, shutil, subprocess, tempfile
from PIL import Image
BASE = 'https://belerostream.live' # o endereço do site
AQUI = pathlib.Path(__file__).resolve().parent; RAIZ = AQUI.parents[2]; SITE = RAIZ / 'site'; PAG = RAIZ / '.github/pagina'
LOGO = (RAIZ / 'pacotes/icones/belero.svg').read_text('utf-8')
LOGO = re.sub(r'width="1024" height="1024"', '', LOGO)
e = html.escape

T = {
'pt': dict(lang='pt-BR', titulo='Abrir no Mac pela primeira vez', desc='Como abrir o Belero Stream no Mac pela primeira vez, passo a passo.',
    intro='Na primeira vez, o Mac bloqueia o Belero Stream. Para liberar, você precisa da senha do Mac. Depois, ele abre normalmente.',
    passos=[('Arraste para Aplicativos', 'Abra o arquivo que você baixou e arraste o Belero Stream para a pasta Aplicativos.'),
            ('Abra o app e feche o aviso', 'O Mac mostra um aviso e não abre o app. Clique em OK. Se aparecer “Mover para o Lixo”, não clique nele.'),
            ('Clique em Abrir Mesmo Assim', 'Abra Ajustes do Sistema e entre em Privacidade e Segurança. Role até Segurança e clique em Abrir Mesmo Assim.'),
            ('Confirme com a sua senha', 'Clique em Abrir e digite a senha do Mac, se ele pedir. O app abre e fica liberado.'),
            ('Permita câmera, microfone e tela', 'Permita quando o Mac pedir. Depois, feche o app e abra de novo, para a tela aparecer na live.')],
    duvidas=[('O botão Abrir Mesmo Assim não aparece', 'Tente abrir o app de novo e volte aos Ajustes do Sistema. O botão só fica lá por cerca de uma hora depois da tentativa.'),
             ('Por que esse aviso aparece?', 'A Apple cobra uma assinatura anual para verificar os apps feitos fora da App Store. O Belero Stream é grátis e não tem essa assinatura, então a Apple não verificou o app.'),
             ('Preciso desligar a proteção do Mac?', 'Não. Você libera só o Belero Stream, e o Mac continua protegendo contra os outros apps. Baixe o Belero Stream só pelo nosso site ou pelo nosso GitHub.'),
             ('Vou ter que fazer isso de novo?', 'Pode ser que sim, quando você baixar uma versão nova. Os passos são os mesmos.')],
    duv='Dúvidas', apple=('Ver a explicação da Apple', 'https://support.apple.com/pt-br/102445'), voltar='Início', outra='English', passo='Passo {}',
    f=dict(apps='Aplicativos', av='O Item Belero Stream Não Foi Aberto', avp='A Apple não pôde verificar se o item Belero Stream está livre de algum malware capaz de danificar o Mac ou comprometer sua privacidade.', ok='OK',
           aj='Ajustes do Sistema', lado=['Geral', 'Acessibilidade', 'Privacidade e Segurança', 'Notificações'], ps='Privacidade e Segurança', seg='Segurança', bloq='Belero Stream foi bloqueado.', mesmo='Abrir Mesmo Assim', q='Abrir o Belero Stream?', abrir='Abrir', cancela='Cancelar', senha='Senha', per=['Câmera', 'Microfone', 'Gravação do Áudio do Sistema e da Tela'])),
'en': dict(lang='en', titulo='Open it on a Mac for the first time', desc='How to open Belero Stream on a Mac for the first time, step by step.',
    intro='The first time, your Mac blocks Belero Stream. You need your Mac password to allow it. After that, it opens normally.',
    passos=[('Drag it to Applications', 'Open the file you downloaded and drag Belero Stream to the Applications folder.'),
            ('Open the app and close the warning', 'Your Mac shows a warning and doesn’t open the app. Click Done. If you see “Move to Trash”, don’t click it.'),
            ('Click Open Anyway', 'Open System Settings and go to Privacy & Security. Scroll down to Security and click Open Anyway.'),
            ('Confirm with your password', 'Click Open and enter your Mac password if asked. The app opens and stays allowed.'),
            ('Allow camera, microphone and screen', 'Allow them when your Mac asks. Then quit the app and open it again, so your screen shows up in the stream.')],
    duvidas=[('I can’t find the Open Anyway button', 'Try to open the app again and go back to System Settings. The button only stays there for about an hour after you try.'),
             ('Why does this warning appear?', 'Apple charges a yearly fee to check apps made outside the App Store. Belero Stream is free and doesn’t have that membership, so Apple hasn’t checked it.'),
             ('Do I need to turn off my Mac’s protection?', 'No. You allow only Belero Stream, and your Mac keeps protecting you from other apps. Only download Belero Stream from our site or our GitHub.'),
             ('Will I have to do this again?', 'You might, when you download a new version. The steps are the same.')],
    duv='Questions', apple=('Read Apple’s explanation', 'https://support.apple.com/en-us/102445'), voltar='Home', outra='Português', passo='Step {}',
    f=dict(apps='Applications', av='“Belero Stream” Not Opened', avp='Apple could not verify “Belero Stream” is free of malware that may harm your Mac or compromise your privacy.', ok='Done',
           aj='System Settings', lado=['General', 'Accessibility', 'Privacy & Security', 'Notifications'], ps='Privacy & Security', seg='Security', bloq='Belero Stream was blocked.', mesmo='Open Anyway', q='Open Belero Stream?', abrir='Open', cancela='Cancel', senha='Password', per=['Camera', 'Microphone', 'Screen & System Audio Recording'])),
}

def fonte(p):
    f = SITE / p
    return f"url(data:font/woff2;base64,{base64.b64encode(f.read_bytes()).decode()})" if f.exists() else 'local("Inter")'
CSS_FIG = f'''@font-face{{font-family:I;src:{fonte("Inter-Regular.woff2")};font-weight:400}}@font-face{{font-family:I;src:{fonte("Inter-SemiBold.woff2")};font-weight:600}}
*{{box-sizing:border-box;margin:0}}body{{background:#000;color:#f2f2f2;font:400 15px/1.4 I,sans-serif}}
.x{{width:640px;height:400px;background:#141615;border-radius:20px;display:grid;place-items:center;overflow:hidden}}
.jan{{background:#232524;border-radius:16px;box-shadow:0 0 0 1px #3b3e3d,0 18px 40px #0009}}
.luz{{display:flex;gap:8px;padding:14px}}.luz i{{width:12px;height:12px;border-radius:50%;background:#5a5d5c}}
b{{font-weight:600}}.logo svg{{display:block;width:100%;height:100%}}
.bt{{border-radius:9px;background:#454847;padding:9px 18px;font-weight:600;text-align:center;white-space:nowrap}}.az{{background:#1f6fe0;color:#fff}}
.aqui{{box-shadow:0 0 0 4px #141615,0 0 0 7px #c0ff2c}}.sua{{color:#b4b8b7}}
.liga{{width:42px;height:25px;border-radius:13px;background:#1f6fe0;padding:2px;display:flex;justify-content:flex-end}}.liga i{{width:21px;height:21px;border-radius:50%;background:#fff}}'''
def figuras(f):
    logo = lambda n: f'<div class="logo" style="width:{n}px;height:{n}px">{LOGO}</div>'
    luz = '<div class="luz"><i></i><i></i><i></i></div>'
    pasta = '<svg viewBox="0 0 120 100" width="112" height="112"><path d="M8 22a9 9 0 0 1 9-9h26l10 11h50a9 9 0 0 1 9 9v46a9 9 0 0 1-9 9H17a9 9 0 0 1-9-9Z" fill="#3f8fd8"/><path d="M8 38h104v41a9 9 0 0 1-9 9H17a9 9 0 0 1-9-9Z" fill="#63b0f2"/><path d="M60 47 45 76M60 47l15 29M49 67h22" fill="none" stroke="#fff" stroke-width="5" stroke-linecap="round"/></svg>'
    seta = '<svg viewBox="0 0 90 30" width="90" height="30"><path d="M4 15h78M69 4l13 11-13 11" fill="none" stroke="#c0ff2c" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/></svg>'
    alerta = '<svg viewBox="0 0 64 58" width="64" height="58"><path d="M28 5.500 4 48a5 5 0 0 0 4.400 7.500h47.200A5 5 0 0 0 60 48L36 5.500a4.600 4.600 0 0 0-8 0Z" fill="#ffd21f"/><path d="M32 20v16M32 44.500v.5" stroke="#111" stroke-width="5.500" stroke-linecap="round"/></svg>'
    return [
f'<div class="jan" style="width:520px;height:290px">{luz}<div style="display:flex;justify-content:center;align-items:center;gap:26px;margin-top:22px;text-align:center"><div style="display:grid;justify-items:center;gap:12px;width:130px">{logo(112)}Belero Stream</div><div style="margin-bottom:30px">{seta}</div><div style="display:grid;justify-items:center;gap:12px;width:130px">{pasta}{e(f["apps"])}</div></div></div>',
f'<div class="jan" style="zoom:1.18;width:380px;padding:26px;display:grid;gap:14px">{alerta}<b style="font-size:17px">{e(f["av"])}</b><p class="sua" style="font-size:14px">{e(f["avp"])}</p><div class="bt az aqui" style="margin-top:6px">{e(f["ok"])}</div></div>',
f'<div class="jan" style="width:580px;height:330px;display:grid;grid-template-columns:210px 1fr;overflow:hidden"><div style="background:#1b1d1c">{luz}<div style="padding:0 10px;display:grid;gap:4px;font-size:13px">' + ''.join(f'<div style="padding:9px 10px;border-radius:8px{";background:#1f6fe0;color:#fff;font-weight:600" if i == 2 else ""}">{e(l)}</div>' for i, l in enumerate(f['lado'])) + f'</div></div><div style="padding:18px 22px"><b style="font-size:17px">{e(f["ps"])}</b><p style="margin:26px 0 10px"><b>{e(f["seg"])}</b></p><div style="background:#2d302f;border-radius:12px;padding:18px;display:grid;gap:18px"><div style="display:flex;gap:12px;align-items:center">{logo(40)}<span>{e(f["bloq"])}</span></div><div class="bt aqui" style="justify-self:end">{e(f["mesmo"])}</div></div></div></div>',
f'<div class="jan" style="zoom:1.18;width:380px;padding:26px;display:grid;gap:16px">{logo(64)}<b style="font-size:17px">{e(f["q"])}</b><div style="display:grid;grid-template-columns:auto 1fr;gap:12px;align-items:center;font-size:14px"><span class="sua">{e(f["senha"])}</span><div style="height:36px;border-radius:8px;background:#161817;box-shadow:0 0 0 1px #4b4e4d;padding:0 12px;display:flex;gap:6px;align-items:center">' + '<i style="width:8px;height:8px;border-radius:50%;background:#f2f2f2"></i>' * 8 + f'</div></div><div style="display:grid;grid-template-columns:1fr 1fr;gap:14px;margin-top:4px"><div class="bt">{e(f["cancela"])}</div><div class="bt az aqui">{e(f["abrir"])}</div></div></div>',
f'<div class="jan" style="width:520px;padding:24px;display:grid;gap:14px"><b style="font-size:17px">{e(f["ps"])}</b>' + ''.join(f'<div style="background:#2d302f;border-radius:12px;padding:14px 16px;display:flex;align-items:center;gap:14px">{logo(36)}<div style="flex:1"><b>{e(p)}</b><div class="sua" style="font-size:13px">Belero Stream</div></div><div class="liga"><i></i></div></div>' for p in f['per']) + '</div>']

NAV = [p for p in ('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', 'C:/Program Files/Google/Chrome/Application/chrome.exe', shutil.which('chromium') or '') if p and pathlib.Path(p).exists()]
if not NAV: raise SystemExit('falta o Edge ou o Chrome')
obra = pathlib.Path(tempfile.mkdtemp(prefix='guia-'))
def navega(pagina, *op):
    h = obra / 'p.html'; h.write_text(pagina, 'utf-8')
    subprocess.run([NAV[0], '--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run', f'--user-data-dir={obra / "perfil"}', *op, h.as_uri()], check=True, timeout=60, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

figs = {}
for k, t in T.items():
    v = figuras(t['f']); foto = obra / 'f.png'
    navega(f'<!doctype html><meta charset=utf-8><style>{CSS_FIG}</style>' + ''.join(f'<div class="x">{x}</div>' for x in v), '--window-size=640,2000', '--force-device-scale-factor=2', f'--screenshot={foto}')
    im = Image.open(foto).convert('RGB')
    figs[k] = []
    for i in range(5):
        q = im.crop((0, i * 800, 1280, i * 800 + 800)); m = Image.new('L', (1280, 800))
        from PIL import ImageDraw
        ImageDraw.Draw(m).rounded_rectangle((0, 0, 1279, 799), 40, fill=255); q.putalpha(m); figs[k].append(q)

# ---------- figuras do GitHub ----------
for i, q in enumerate(figs['pt'], 1): q.save(PAG / f'mac-{i}.webp', quality=90, method=6)

# ---------- PDF de dentro do .dmg: uma folha em português e uma em inglês ----------
def dado(q):
    f = obra / 'd.png'; q.save(f); return 'data:image/png;base64,' + base64.b64encode(f.read_bytes()).decode()
folhas = ''.join(f'<section lang="{t["lang"]}"><header><div class="logo">{LOGO}</div>Belero Stream</header><h1>{e(t["titulo"])}</h1><p>{e(t["intro"])}</p>'
    + ''.join(f'<div class="p"><img src="{dado(figs[k][i])}"><div><h2>{i + 1}. {e(a)}</h2><p>{e(b)}</p></div></div>' for i, (a, b) in enumerate(t['passos']))
    + f'<p class="n"><b>{e(t["duvidas"][0][0])}.</b> {e(t["duvidas"][0][1])}</p><p class="n"><b>{e(t["duvidas"][2][0])}</b> {e(t["duvidas"][2][1])}</p></section>' for k, t in T.items())
navega(f'''<!doctype html><html lang="pt-BR"><meta charset=utf-8><title>Abrir o Belero Stream no Mac</title><style>{CSS_FIG.split("*{")[0]}@page{{size:210mm 297mm;margin:0}}*{{box-sizing:border-box;margin:0}}body{{font:400 11.5pt/1.45 I,sans-serif;color:#111}}
section{{width:210mm;height:296mm;padding:13mm 16mm;break-after:page;overflow:hidden}}section:last-child{{break-after:auto}}header{{display:flex;align-items:center;gap:3mm;font-weight:600}}.logo{{width:9mm;height:9mm}}.logo svg{{display:block;width:100%;height:100%}}
h1{{font-size:21pt;line-height:1.15;margin:5mm 0 2mm}}.p{{display:grid;grid-template-columns:62mm 1fr;gap:7mm;align-items:center;margin-top:4mm}}.p img{{width:100%;display:block}}h2{{font-size:13pt;margin-bottom:1mm}}.n{{font-size:10pt;margin-top:3mm}}b{{font-weight:600}}</style>{folhas}''',
    '--no-pdf-header-footer', f'--print-to-pdf={AQUI / "Como abrir - How to open.pdf"}')

# ---------- páginas do site ----------
if SITE.exists():
    for k, t in T.items():
        for i, q in enumerate(figs[k], 1): q.save(SITE / f'img/mac-{i}{"" if k == "pt" else "-en"}.webp', quality=90, method=6)
        o = 'en' if k == 'pt' else 'pt'
        passos = ''.join(f'<li><div><h2>{e(a)}</h2><p>{e(b)}</p></div><img src="/img/mac-{i}{"" if k == "pt" else "-en"}.webp" width="1280" height="800" alt="" {"" if i == 1 else "loading=lazy"}></li>\n' for i, (a, b) in enumerate(t['passos'], 1))
        duv = ''.join(f'<h3>{e(a)}</h3><p>{e(b)}</p>\n' for a, b in t['duvidas'])
        casa, eu, la = (('/', '/mac.html', '/en/mac.html') if k == 'pt' else ('/en/', '/en/mac.html', '/mac.html'))
        f = SITE / eu.lstrip('/'); f.write_text(f'''<!doctype html>
<html lang="{t['lang']}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{e(t['titulo'])} | Belero Stream</title>
<meta name="description" content="{e(t['desc'])}">
<link rel="icon" href="/logo.svg">
<link rel="stylesheet" href="/estilo.css">
<script>try{{if(localStorage.modo=='claro')document.documentElement.dataset.tema='claro'}}catch(e){{}}</script>
<link rel="canonical" href="{BASE}{eu}">
<link rel="alternate" hreflang="{t['lang']}" href="{BASE}{eu}"><link rel="alternate" hreflang="{T[o]['lang']}" href="{BASE}{la}">
<meta property="og:title" content="{e(t['titulo'])}"><meta property="og:description" content="{e(t['desc'])}"><meta property="og:image" content="{BASE}/img/compartilhar{"" if k == "pt" else "-en"}.jpg">
</head>
<body>
<header><div class="caixa"><a class="marca" href="{casa}" style="color:inherit;text-decoration:none"><img class="logo" src="/logo.svg" alt="">Belero Stream</a><nav><a href="{casa}">{t['voltar']}</a><a href="{la}" lang="{T[o]['lang']}">{t['outra']}</a></nav></div></header>
<div class="caixa"><main class="guia texto">
<h1>{e(t['titulo'])}</h1>
<p class="abre">{e(t['intro'])}</p>
<ol class="passos">
{passos}</ol>
<section><h2>{t['duv']}</h2>
{duv}<p><a href="{t['apple'][1]}">{e(t['apple'][0])}</a></p></section>
</main></div>
<footer><div class="caixa">Belero Stream, {'feito pela Fyw' if k == 'pt' else 'made by Fyw'}.</div></footer>
</body>
</html>
''', 'utf-8')
shutil.rmtree(obra, ignore_errors=True)
print('pronto')
