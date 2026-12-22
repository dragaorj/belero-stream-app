#!/bin/bash
# Compila e monta o .deb do Belero Stream. Uso: bash pacotes/linux/pacote.sh [pasta de compilação] [pasta de saída]
# Precisa de: g++ cmake ninja-build python3 libobs-dev libsdl3-dev libcairo2-dev libx11-dev libxext-dev libxfixes-dev libxtst-dev.
# O pacote serve para o sistema onde foi montado e para os mais novos com as mesmas bibliotecas.
set -euo pipefail
umask 022
raiz=$(cd "$(dirname "$0")/../.." && pwd)
obra=$(realpath -m "${1:-$HOME/.cache/belero-stream/obra}")
saida=$(realpath -m "${2:-$HOME/.cache/belero-stream/pacotes}")
aqui=$raiz/pacotes/linux
versao=$(sed -n 's/^#define VERSAO "\(.*\)"/\1/p' "$raiz/src/versao.h")
arq=$(dpkg --print-architecture)
[ -n "$versao" ] || { echo "não achei a versão em src/versao.h"; exit 1; }

# FYW_MEDIR é só dos testes. O prefix-map tira do programa o caminho desta máquina.
cmake -S "$raiz" -B "$obra" -G Ninja -DCMAKE_BUILD_TYPE=Release -DFYW_MEDIR=OFF -DCMAKE_CXX_FLAGS="-ffile-prefix-map=\"$raiz\"=."
cmake --build "$obra"

p=$(mktemp -d); trap 'rm -rf "$p"' EXIT; chmod 755 "$p"
install -Dm755 -s "$obra/belero-stream" "$p/usr/bin/belero-stream"
if grep -qaF "$raiz" "$p/usr/bin/belero-stream"; then echo "o programa ficou com o caminho desta máquina dentro"; exit 1; fi
if [[ $(readelf -d "$p/usr/bin/belero-stream") =~ (RPATH|RUNPATH) ]]; then echo "o programa procura bibliotecas fora do sistema"; exit 1; fi
install -Dm644 "$aqui/com.belero.stream.desktop" "$p/usr/share/applications/com.belero.stream.desktop"
for n in 16 22 24 32 48 64 128 256 512; do
	install -Dm644 "$raiz/pacotes/icones/$n.png" "$p/usr/share/icons/hicolor/${n}x$n/apps/com.belero.stream.png"
done
install -Dm644 "$raiz/pacotes/icones/belero.svg" "$p/usr/share/icons/hicolor/scalable/apps/com.belero.stream.svg"
doc=$p/usr/share/doc/belero-stream
install -Dm644 "$aqui/copyright" "$doc/copyright"
install -m644 "$raiz/LICENCAS.md" "$raiz/assets/OFL-1.1.txt" "$raiz/assets/GPL-2.0.txt" "$raiz/assets/GPL-3.0.txt" "$raiz/assets/licencas-terceiros.txt" "$raiz/assets/icones/LICENSE-phosphor.txt" "$doc/"

deps=$(python3 "$aqui/dependencias.py" "$p/usr/bin/belero-stream")
mkdir "$p/DEBIAN"
cat > "$p/DEBIAN/control" <<F
Package: belero-stream
Version: $versao
Architecture: $arq
Maintainer: ${MANTENEDOR:-FYW <belero-stream@localhost>}
Section: video
Priority: optional
Installed-Size: $(du -sk --exclude=DEBIAN "$p" | cut -f1)
Depends: $deps, obs-studio (>= 32.1.0), obs-plugins, xdg-utils | libglib2.0-bin, hicolor-icon-theme
Recommends: libheif1, libwebpdemux2, libnotify-bin, fonts-noto-core, fonts-noto-cjk, fonts-noto-color-emoji
Description: live streaming and recording studio
 Belero Stream makes live streams and recordings with screen, webcam and
 sound, in landscape and portrait at the same time. It runs on the OBS
 Studio engine (libobs) installed on the system.
 .
 Estúdio de live e gravação com tela, webcam e som, na versão deitada e na
 em pé ao mesmo tempo. Usa o motor do OBS Studio instalado no sistema.
F
(cd "$p" && find usr -type f -print0 | sort -z | xargs -0 md5sum) > "$p/DEBIAN/md5sums"
mkdir -p "$saida"
deb=$saida/belero-stream_${versao}_$arq.deb
dpkg-deb --root-owner-group -Zxz --build "$p" "$deb"
(cd "$saida" && sha256sum "$(basename "$deb")" > "$(basename "$deb").sha256")
dpkg-deb -I "$deb"
