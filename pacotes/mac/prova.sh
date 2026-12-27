#!/bin/bash
# Abre o app montado e passa por ele: boas-vindas, páginas, gravação e fechamento. Roda na máquina de teste do GitHub (mac.yml).
# Uso: bash pacotes/mac/prova.sh <Belero Stream.app> <pasta das provas>
set -uo pipefail
app=$1; d=$2; mkdir -p "$d/dados"; d=$(cd "$d" && pwd)
swiftc -O "$(dirname "$0")/prova.swift" -o "$d/prova" || exit 1
ruim=0
vivo() { kill -0 $p 2>/dev/null || { echo "FALHOU: o app fechou sozinho em \"$1\""; tail -60 "$d/saida.txt"; ls -t ~/Library/Logs/DiagnosticReports/*.ips 2>/dev/null | head -1 | while read -r f; do cp "$f" "$d/"; head -c 9000 "$f"; done; exit 1; }; }
passo() { # nome regex espera
	echo "## $1"
	[ -z "$2" ] || "$d/prova" clica "$d/antes.png" "$2" || ruim=1
	sleep "$3"; vivo "$1"; "$d/prova" ve "$d/$1.png" || ruim=1
}
fecha() {
	echo "## fechou"
	kill $p; for i in 1 2 3 4 5 6 7 8 9 10; do kill -0 $p 2>/dev/null || break; sleep 1; done
	if kill -0 $p 2>/dev/null; then echo "FALHOU: não fechou em 10 s"; kill -9 $p; ruim=1; else echo "sim"; fi
}

echo "# 1. Primeira vez: aberto pelo sistema, como quem clica no ícone, sem permissão nenhuma"
mkdir -p "$d/primeira"; printf '[app]\nboas_vindas=0\n' > "$d/primeira/config.ini"
open -n -a "$app" --env FYW_DADOS="$d/primeira" --stdout "$d/primeira/saida.txt" --stderr "$d/primeira/saida.txt" || exit 1
p=; for i in $(seq 20); do p=$(pgrep -f "$app/Contents/MacOS/Belero Stream" | head -1); [ -n "$p" ] && break; sleep .5; done
[ -n "$p" ] || { echo "FALHOU: não abriu"; exit 1; }
sleep 6
# microfone; quando não acha mais nenhum pedido, segue
for i in 1 2 3; do "$d/prova" clica "$d/pedido$i.png" '^(Allow|OK|Permitir)$' | sed 's/^FALHOU: não achei .*/nenhum outro pedido de permissão/' || break; sleep 2; done
passo 1-boas-vindas "" 6
passo 2-pulou '^(Pular|Skip)$' 3
passo 2-vertical '^.{0,3}Vertical$' 3
fecha

echo "# 2. Uso normal: aberto pelo terminal, que nesta máquina já pode ver a tela"
# A máquina não tem placa de vídeo: menos quadros e só a versão deitada, para dar tempo de desenhar. A primeira parte já abriu as duas.
mkdir -p "$d/dados"; printf '[app]\nduas_versoes=0\ntela_leve=1\n' > "$d/dados/config.ini"
BELERO_QUADROS=10 FYW_DADOS="$d/dados" "$app/Contents/MacOS/Belero Stream" > "$d/saida.txt" 2>&1 & p=$!
passo 3-abriu "" 16
# No Apple Silicon com macOS 15 o motor pede a tela em 16 bits por cor ("meio"). A máquina virtual do GitHub entrega essa imagem em branco
# até sem o nosso app: ali o vídeo só prova a tela de pausa (3 cores), e a imagem da tela fica para um Mac de verdade.
minimo=20; "$d/prova" fluxo bgra; "$d/prova" fluxo meio | tee "$d/meio.txt"
[ "$(uname -m)" = arm64 ] && grep -q 'com 1 cores (meio)' "$d/meio.txt" && { minimo=3; echo "AVISO: esta máquina não entrega a tela no formato do motor"; }
passo 4-so-tela '^(Só tela|Screen only)$' 12
"$d/prova" cores "$d/4-so-tela.png"
passo 5-gravando '(Gravar|Record)$' 20
"$d/prova" cores "$d/5-gravando.png"
"$d/prova" clica "$d/antes.png" '^(Pausa|Break)$'; sleep 12; "$d/prova" ve "$d/5-pausa.png"; "$d/prova" cores "$d/5-pausa.png"
passo 6-parou '(Parar|Stop)$' 5
echo "## gravações"
find "$d/dados" -newer "$d/prova" -type f \( -name '*.mp4' -o -name '*.mov' -o -name '*.mkv' \) 2>/dev/null | tee "$d/videos.txt"
[ -s "$d/videos.txt" ] || { echo "FALHOU: nenhum vídeo"; ruim=1; }
while read -r f; do ls -l "$f"; "$d/prova" video "$f" $minimo || ruim=1; done < "$d/videos.txt"
fecha

echo "# 3. Tema feito pela pessoa, no escuro e no claro"
meu='7|1|FFE1E2 FFFFFF F43F5E FF9EA5 FAA7EA C8BDFF 0|1D0305 2B1012 F43F5E 962D39 792669 543890 0 p1=*FFD23F|Chá das cinco'
for t in "115 0" "114 1"; do set -- $t # 100 + 2 x número do tema, + 1 no escuro
	mkdir -p "$d/tema-$1"; printf '[app]\nvisual_legado=1\ntemas_meus=1\ntema_meu0=%s\nminha_cor=16007006\nmescla=%s\nmodo=%s\ntema=8\nidioma=pt-BR\nduas_versoes=0\ntela_leve=1\n' "$meu" "$1" "$2" > "$d/tema-$1/config.ini"
	BELERO_QUADROS=10 FYW_DADOS="$d/tema-$1" "$app/Contents/MacOS/Belero Stream" > "$d/saida.txt" 2>&1 & p=$!
	passo "7-tema-$1" "" 14; "$d/prova" cores "$d/7-tema-$1.png"; fecha
	if [ "$(tr -d '\r' < "$d/tema-$1/config.ini" | grep -cxF -e "tema_meu0=$meu" -e "mescla=$1")" = 2 ]; then echo "tema $1: continua guardado e em uso"; else echo "FALHOU: o tema $1 não ficou guardado"; ruim=1; fi
done
for q in primeira dados; do
	echo "## diário: $q"; head -c 300 "$d/$q/travadas.txt" 2>/dev/null
	grep -E '\[(100|200)\]|lagged|drawn|Tela|initialized' "$d/$q/log.txt" | head -c 12000
done
echo "## o que o app escreveu"; tail -40 "$d/saida.txt"
rm -f "$d/prova"
exit $ruim
