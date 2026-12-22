#!/bin/bash
# Compila e roda as provas do sistema.cpp e do rede.cpp. Sai com 0 se tudo passou. Extra do g++ pela variável X.
D=$(cd "$(dirname "$0")" && pwd); T=$(mktemp -d); trap 'kill $S 2>/dev/null; rm -rf "$T"' EXIT; R=0
g++ -std=gnu++17 -g -O1 -Wall -Wno-parentheses $X -I"$D/../inc" "$D/teste.cpp" -o "$T/teste" -rdynamic -pthread -ldl || exit 1
mkdir "$T/p"; export PX_PASTA="$T/p" PATH=/usr/bin:/bin
cp "$D/pedidos.txt" "$T/"
# Única diferença aceita: num arquivo vazio o Windows deixa uma linha em branco antes da primeira seção.
"$T/teste" ouro "$T/pedidos.txt" > "$T/saiu"
if diff <(sed 's/^\\n\[a\]/[a]/' "$D/ouro.txt") "$T/saiu"; then echo "igual ao Windows em $(wc -l < "$T/saiu") perguntas"; else R=1; fi
python3 "$D/servidor.py" "$T" & S=$!
for i in $(seq 100); do [ -s "$T/portas" ] && break; sleep .1; done
"$T/teste" tudo $(cat "$T/portas") || R=1
for t in 1 2; do
	rm -f "$T/pronto" "$T/mostrou"
	V=$(dbus-run-session -- bash -c "python3 '$D/barramento.py' '$T' $t & for i in \$(seq 50); do [ -e '$T/pronto' ] && break; sleep .1; done; '$T/teste' barramento; kill %1" 2>/dev/null)
	echo "barramento: $V $(cat "$T/mostrou")"
	[ "$V $(cat "$T/mostrou")" = "claro=$((t - 1)) escuro=$((2 - t)) mostrar=0 file:///tmp/a%2C%20%C3%A7.txt" ] || R=1
done
exit $R
