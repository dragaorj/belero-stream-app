#!/bin/bash
# Abre o app montado e passa por ele: boas-vindas, páginas, gravação e fechamento. Roda na máquina de teste do GitHub (mac.yml).
# Uso: bash pacotes/mac/prova.sh <Belero Stream.app> <pasta das provas>
set -uo pipefail
app=$1; d=$2; mkdir -p "$d/dados"; d=$(cd "$d" && pwd)
swiftc -O "$(dirname "$0")/prova.swift" -o "$d/prova" || exit 1
export FYW_DADOS="$d/dados"
ruim=0
"$app/Contents/MacOS/Belero Stream" > "$d/saida.txt" 2>&1 & p=$!
vivo() { kill -0 $p 2>/dev/null || { wait $p; echo "FALHOU: o app fechou sozinho em \"$1\" (código $?)"; tail -60 "$d/saida.txt"; ls -t ~/Library/Logs/DiagnosticReports/*.ips 2>/dev/null | head -1 | while read -r f; do cp "$f" "$d/"; head -c 9000 "$f"; done; exit 1; }; }
passo() { # nome regex espera
	echo "## $1"
	[ -z "$2" ] || "$d/prova" clica "$d/antes.png" "$2" || ruim=1
	sleep "$3"; vivo "$1"; "$d/prova" ve "$d/$1.png" || ruim=1
}
passo 1-abriu "" 10
passo 2-inicio '^(Pular|Skip)$' 3
passo 3-so-tela '^(Só tela|Screen only)$' 3
passo 4-vertical '^.{0,3}Vertical$' 3
passo 5-gravando '(Gravar|Record)$' 12
passo 6-parou '(Parar|Stop)( |$)|Gravando|Recording' 5
echo "## gravações"
find ~/Movies ~/Desktop ~/Documents "$d/dados" -newer "$d/prova" -type f \( -name '*.mp4' -o -name '*.mov' -o -name '*.mkv' \) 2>/dev/null | tee "$d/videos.txt"
[ -s "$d/videos.txt" ] || { echo "FALHOU: nenhum vídeo"; ruim=1; }
while read -r f; do ls -l "$f"; "$d/prova" video "$f"; done < "$d/videos.txt"
echo "## fechou"
kill $p; for i in 1 2 3 4 5 6 7 8 9 10; do kill -0 $p 2>/dev/null || break; sleep 1; done
if kill -0 $p 2>/dev/null; then echo "FALHOU: não fechou em 10 s"; kill -9 $p; ruim=1; else wait $p; echo "código $?"; fi
echo "## o que o app escreveu"; tail -60 "$d/saida.txt"
find "$d/dados" -type f | sed "s#$d/##"
rm -f "$d/prova"
exit $ruim
