#!/bin/bash
# Abre o app montado e passa por ele: boas-vindas, páginas, gravação e fechamento. Roda na máquina de teste do GitHub (mac.yml).
# Uso: bash pacotes/mac/prova.sh <Belero Stream.app> <pasta das provas>
set -uo pipefail
app=$1; d=$2; mkdir -p "$d/dados"; d=$(cd "$d" && pwd)
swiftc -O "$(dirname "$0")/prova.swift" -o "$d/prova" || exit 1
ruim=0
# Aberto pelo sistema, como quem clica no ícone.
open -n -a "$app" --env FYW_DADOS="$d/dados" --stdout "$d/saida.txt" --stderr "$d/saida.txt" || exit 1
p=; for i in $(seq 20); do p=$(pgrep -f "$app/Contents/MacOS/Belero Stream" | head -1); [ -n "$p" ] && break; sleep .5; done
[ -n "$p" ] || { echo "FALHOU: não abriu"; exit 1; }
( sleep 20; sample $p 2 -file "$d/amostra.txt" > /dev/null 2>&1 ) & # o que ele faz enquanto abre
vivo() { kill -0 $p 2>/dev/null || { echo "FALHOU: o app fechou sozinho em \"$1\""; tail -60 "$d/saida.txt"; ls -t ~/Library/Logs/DiagnosticReports/*.ips 2>/dev/null | head -1 | while read -r f; do cp "$f" "$d/"; head -c 9000 "$f"; done; exit 1; }; }
passo() { # nome regex espera
	echo "## $1"
	[ -z "$2" ] || "$d/prova" clica "$d/antes.png" "$2" || ruim=1
	sleep "$3"; vivo "$1"; "$d/prova" ve "$d/$1.png" || ruim=1
}
echo "## pedidos do sistema"
sleep 6
for i in 1 2 3 4 5; do # microfone: permitir; comandar o Mac: negar, para ver o app sem isso
	"$d/prova" clica "$d/pedido$i.png" '^(Allow|OK|Permitir)$' || "$d/prova" clica "$d/pedido$i.png" '^(Deny|Negar)$' || break
	sleep 2
done
passo 1-abriu "" 8
"$d/prova" cores "$d/1-abriu.png"
passo 2-inicio '^(Pular|Skip)$' 3
passo 3-so-tela '^(Só tela|Screen only)$' 3
"$d/prova" cores "$d/3-so-tela.png"
passo 4-vertical '^.{0,3}Vertical$' 3
passo 5-gravando '(Gravar|Record)$' 12
passo 6-parou '(Parar|Stop)( |$)|Gravando|Recording' 5
echo "## gravações"
find ~/Movies ~/Desktop ~/Documents "$d/dados" -newer "$d/prova" -type f \( -name '*.mp4' -o -name '*.mov' -o -name '*.mkv' \) 2>/dev/null | tee "$d/videos.txt"
[ -s "$d/videos.txt" ] || { echo "FALHOU: nenhum vídeo"; ruim=1; }
while read -r f; do ls -l "$f"; "$d/prova" video "$f"; done < "$d/videos.txt"
echo "## fechou"
kill $p; for i in 1 2 3 4 5 6 7 8 9 10; do kill -0 $p 2>/dev/null || break; sleep 1; done
if kill -0 $p 2>/dev/null; then echo "FALHOU: não fechou em 10 s"; kill -9 $p; ruim=1; else echo "sim"; fi
echo "## o que o app escreveu"; tail -60 "$d/saida.txt"
echo "## travadas"; head -c 6000 "$d/dados/travadas.txt" 2>/dev/null
echo "## diário"; head -c 30000 "$d/dados/log.txt" 2>/dev/null
echo "## depois de aberto"; grep -A70 'Thread_.*[Mm]ain' "$d/amostra.txt" 2>/dev/null | head -80 | cut -c1-200
rm -f "$d/prova"
exit $ruim
