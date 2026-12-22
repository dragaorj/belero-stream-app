#!/bin/bash
# Compila o Belero Stream e monta o "Belero Stream.app" e o .dmg. Só roda em Mac.
# Testado só no Apple Silicon, pelo .github/workflows/mac.yml. No Intel o Homebrew compila tudo do zero (LLVM e Rust junto) e leva horas.
# Uso: bash pacotes/mac/pacote.sh [pasta de trabalho] [pasta de saída]
# Precisa do Xcode e de: brew install cmake ninja pkgconf sdl3 cairo freetype fontconfig harfbuzz librsvg webp simde
# Não apaga nada: cada rodada monta o app numa pasta nova (dmg.XXXXXX) dentro da pasta de trabalho.
set -euo pipefail
raiz=$(cd "$(dirname "$0")/../.." && pwd)
obra=${1:-$HOME/Library/Caches/belero-stream-obra}
saida=${2:-$obra/pacotes}
aqui=$raiz/pacotes/mac
versao=$(sed -n 's/^#define VERSAO "\(.*\)"/\1/p' "$raiz/src/versao.h")
[ -n "$versao" ] || { echo "não achei a versão em src/versao.h"; exit 1; }

# O motor é o OBS oficial, na mesma versão do Windows. Os hashes são os que o GitHub publica em cada arquivo do lançamento.
obs=33.0.3
url=https://github.com/obsproject/obs-studio/releases/download/$obs
fontes_hash=784879e4ce0c5cc69a34bb6ae0ed7f0a7c5fad59950ba04c3b43614f1df41a0c
case $(uname -m) in
	arm64) nome=Apple; motor_hash=92212873b6f84c54285203cac3f846590ac00dfad76b312cf266100ff5edf0c8;;
	x86_64) nome=Intel; motor_hash=45269723d1265563524cb3d635fe090a0b0e1104e3a2eb02ee5355bd16742903;;
	*) echo "processador que não conheço: $(uname -m)"; exit 1;;
esac
mkdir -p "$obra" "$saida"
obra=$(cd "$obra" && pwd); saida=$(cd "$saida" && pwd)

baixa() { # arquivo hash
	if [ ! -f "$obra/$1" ]; then
		curl -fL --proto '=https' --retry 3 -o "$obra/$1.parte" "$url/$1"
		mv "$obra/$1.parte" "$obra/$1"
	fi
	echo "$2  $obra/$1" | shasum -a 256 -c - || { echo "não confere com o original; apague e rode de novo: $obra/$1"; exit 1; }
}
baixa "OBS-Studio-$obs-macOS-$nome.dmg" "$motor_hash"
baixa "OBS-Studio-$obs-Sources.tar.gz" "$fontes_hash"

if [ ! -d "$obra/OBS.app" ]; then
	monte=$(mktemp -d)
	hdiutil attach -nobrowse -readonly -mountpoint "$monte" "$obra/OBS-Studio-$obs-macOS-$nome.dmg"
	ditto "$monte/OBS.app" "$obra/OBS.parte" || { hdiutil detach "$monte"; exit 1; }
	hdiutil detach "$monte"
	mv "$obra/OBS.parte" "$obra/OBS.app"
fi
codesign --verify --strict "$obra/OBS.app"
if [ ! -f "$obra/fontes/libobs/obsconfig.h" ]; then
	mkdir -p "$obra/fontes"
	tar -xzf "$obra/OBS-Studio-$obs-Sources.tar.gz" -C "$obra/fontes" --strip-components 1
	# O que o CMake do OBS geraria; aqui só os cabeçalhos são usados.
	printf '#pragma once\n#define OBS_DATA_PATH "data"\n#define OBS_PLUGIN_PATH ""\n#define OBS_PLUGIN_DESTINATION ""\n#define OBS_RELEASE_CANDIDATE 0\n#define OBS_BETA 0\n' > "$obra/fontes/libobs/obsconfig.h"
fi

# As bibliotecas do Homebrew são feitas para o macOS desta máquina; o app não abre em um mais antigo.
MACOSX_DEPLOYMENT_TARGET=$(sw_vers -productVersion | cut -d. -f1).0
CPATH=$(brew --prefix simde)/include # os cabeçalhos do libobs pedem o simde no Apple Silicon
export MACOSX_DEPLOYMENT_TARGET CPATH
cmake -S "$raiz" -B "$obra/build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DFYW_MEDIR=OFF \
	-DOBS_APP="$obra/OBS.app" -DOBS_INC="$obra/fontes/libobs"
cmake --build "$obra/build" -- -k 0 # segue até o fim para mostrar todos os erros de uma vez

pasta=$(mktemp -d "$obra/dmg.XXXXXX")
python3 "$aqui/monta.py" "$obra/build/Belero Stream.app/Contents/MacOS/Belero Stream" "$obra/OBS.app" "$(brew --prefix)" "$versao" "$pasta/Belero Stream.app"
ln -s /Applications "$pasta/Applications"
cp "$aqui/guia/Como abrir - How to open.pdf" "$pasta/" # o Mac bloqueia o app na primeira vez; o guia ensina a liberar
dmg="$saida/Belero-Stream-$versao-mac-$(uname -m).dmg"
hdiutil create -ov -volname "Belero Stream" -srcfolder "$pasta" -fs HFS+ -format UDZO "$dmg"
(cd "$saida" && shasum -a 256 "$(basename "$dmg")" > "$(basename "$dmg").sha256")
ls -l "$saida"
