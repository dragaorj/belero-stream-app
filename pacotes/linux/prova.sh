#!/bin/bash
# Instala o .deb, abre o app numa tela virtual, sem som e sem os dados de ninguém, fotografa, fecha e remove. Roda como root num Ubuntu descartável (linux.yml).
# Uso: bash pacotes/linux/prova.sh <pacote.deb> <pasta das provas>
set -uo pipefail
deb=$(readlink -f "$1"); mkdir -p "$2"; d=$(readlink -f "$2"); ruim=0; export DEBIAN_FRONTEND=noninteractive
certo() { if "${@:2}"; then echo "certo: $1"; else echo "FALHOU: $1"; ruim=1; fi; }
nada() { ! "$@"; }
echo "# 1. Instalar"; . /etc/os-release; echo "$PRETTY_NAME"
apt-get update -qq; apt-get install -y -qq xvfb xauth ffmpeg xxd procps > /dev/null 2>&1
certo "instalou" apt-get install -y -qq "$deb" > "$d/apt.txt" 2>&1 || tail -20 "$d/apt.txt"
grep -h '^\(certo\|FALHOU\)' "$d/apt.txt"; dpkg -s belero-stream | grep -E '^(Status|Version|Maintainer)'; dpkg -s obs-studio | grep '^Version'
app=$(dpkg -L belero-stream | grep '/bin/' | head -1); certo "todas as bibliotecas estão no sistema" nada grep -q 'not found' <(ldd "$(readlink -f "$app")" 2>&1)
export HOME=$d/casa XDG_RUNTIME_DIR=$d/casa/run XDG_CONFIG_HOME=$d/casa/.config; mkdir -p "$XDG_RUNTIME_DIR"; chmod 700 "$XDG_RUNTIME_DIR"; unset PULSE_SERVER WAYLAND_DISPLAY DBUS_SESSION_BUS_ADDRESS
Xvfb :91 -screen 0 1600x900x24 -nolisten tcp > /dev/null 2>&1 & tela=$!; sleep 2; export DISPLAY=:91
foto() { ffmpeg -loglevel error -y -f x11grab -video_size 1600x900 -i :91 -frames:v 1 "$d/$1.png" < /dev/null; echo "foto: $1, $(ffmpeg -loglevel error -i "$d/$1.png" -vf scale=160:90 -f rawvideo -pix_fmt rgb24 - < /dev/null | xxd -p -c3 | sort -u | wc -l) cores"; }
roda() { # nome, ajustes: abre, espera, fotografa e fecha
	mkdir -p "$d/dados-$1"; printf "[app]\n$2" > "$d/dados-$1/config.ini"
	FYW_DADOS="$d/dados-$1" FYW_AQUI=1 BELERO_QUADROS=10 "$app" > "$d/saida-$1.txt" 2>&1 & local p=$!; sleep 16
	certo "$1: aberto depois de 16 s" kill -0 $p; foto "$1"
	kill -TERM $p 2>/dev/null; for i in $(seq 20); do kill -0 $p 2>/dev/null || break; sleep .5; done
	certo "$1: fechou em até 10 s" nada kill -0 $p 2>/dev/null; kill -9 $p 2>/dev/null; wait $p; echo "código $?"
}
echo; echo "# 2. Primeira vez"; roda primeira-vez 'boas_vindas=0\n'
echo; echo "# 3. Modo legado: temas prontos e temas da pessoa"
for t in "38 1 21" "39 0 22" "40 1 23" "41 0 24"; do set -- $t; roda "tema-$1" "visual_legado=1\nmescla=$1\nmodo=$2\ntema=$3\nidioma=pt-BR\nduas_versoes=0\ntela_leve=1\n"; done
meu='7|1|FFE1E2 FFFFFF F43F5E FF9EA5 FAA7EA C8BDFF 0|1D0305 2B1012 F43F5E 962D39 792669 543890 0 p1=*FFD23F|Chá das cinco'
for t in "114 1" "115 0"; do set -- $t # de 100 para cima é tema da pessoa: 100 + 2 x número, + 1 no escuro
	roda "tema-$1" "visual_legado=1\ntemas_meus=1\ntema_meu0=$meu\nminha_cor=16007006\nmescla=$1\nmodo=$2\ntema=8\nidioma=pt-BR\nduas_versoes=0\ntela_leve=1\n"
	certo "tema-$1: o tema da pessoa continua guardado e em uso" test "$(grep -cxF -e "tema_meu0=$meu" -e "mescla=$1" <(tr -d '\r' < "$d/dados-tema-$1/config.ini"))" = 2
done
echo; echo "# 3b. Quem vem de uma versão antiga: entra o visual novo, e o tema de antes fica guardado para o Modo legado"
roda atualizou "temas_meus=1\ntema_meu0=$meu\nminha_cor=16007006\nmescla=114\nmodo=1\ntema=8\nidioma=pt-BR\nboas_vindas=1\n"
certo "atualizou: o tema da pessoa continua guardado" grep -qxF "tema_meu0=$meu" <(tr -d '\r' < "$d/dados-atualizou/config.ini")
certo "atualizou: o Modo legado lembra o tema de antes" grep -qE '^novo_tema=.*\|114\|' <(tr -d '\r' < "$d/dados-atualizou/config.ini")
kill $tela
echo; echo "# 4. Remover"
certo "removeu" apt-get remove -y -qq belero-stream > "$d/apt2.txt" 2>&1; grep -h '^\(certo\|FALHOU\)' "$d/apt2.txt"; certo "nada do app ficou no sistema" test ! -e "$app"
echo; echo "# O que o app escreveu"; for f in "$d"/saida-*.txt; do echo "## ${f##*/}"; tail -4 "$f" | cut -c1-200; done
exit $ruim
