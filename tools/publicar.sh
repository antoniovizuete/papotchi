#!/bin/bash
# Publica una versión nueva de Papotchi en GitHub Releases:
#   tools/publicar.sh "Novedades de esta versión"
# Sube VERSION en uno, pasa las pruebas, compila y crea la release. Si algo falla, deja VERSION como estaba.
set -euo pipefail
cd "$(dirname "$0")/.."

fallo() { echo "ERROR: $*" >&2; exit 1; }

FICHERO=src/version.h
PIO=${PIO:-$HOME/.local/bin/pio}
BIN=.pio/build/potchi/firmware.bin
# certificados de la red corporativa, si existen
[ -f "$HOME/.ca-bundle.pem" ] && export REQUESTS_CA_BUNDLE="$HOME/.ca-bundle.pem"

REPO=$(sed -n 's/^const char REPO\[\] = "\(.*\)";.*/\1/p' "$FICHERO")
ACTUAL=$(sed -n 's/^const int VERSION = \([0-9]*\);.*/\1/p' "$FICHERO")
[ -n "$ACTUAL" ] || fallo "no encuentro VERSION en $FICHERO"
[ -n "$REPO" ] || fallo "falta el repositorio: pon REPO = \"usuario/repositorio\" en $FICHERO"
command -v gh >/dev/null || fallo "falta GitHub CLI: brew install gh"
[ -x "$PIO" ] || fallo "no encuentro PlatformIO en $PIO"

VISIBLE=$(gh repo view "$REPO" --json visibility -q .visibility) || fallo "no puedo ver $REPO (¿existe? ¿has hecho gh auth login?)"
[ "$VISIBLE" = PUBLIC ] || fallo "$REPO no es público: las placas no podrían descargar la versión"

NUEVA=$((ACTUAL + 1))
NOTAS=${*:-"Versión $NUEVA"}
if gh release view "v$NUEVA" --repo "$REPO" >/dev/null 2>&1; then fallo "v$NUEVA ya está publicada: revisa VERSION en $FICHERO"; fi

TMP=$(mktemp -d "${TMPDIR:-/tmp}/papotchi.XXXXXX")
cp "$FICHERO" "$TMP/version.h"
PUBLICADA=no
al_salir() {
  if [ "$PUBLICADA" = no ]; then
    cp "$TMP/version.h" "$FICHERO"
    echo "No se ha publicado nada; VERSION sigue en $ACTUAL." >&2
  fi
  rm -rf "$TMP"
}
trap al_salir EXIT

echo "== Papotchi v$NUEVA -> $REPO"
sed -i '' "s/^const int VERSION = $ACTUAL;/const int VERSION = $NUEVA;/" "$FICHERO"

echo "== Pruebas"
for prueba in test/test_*.cpp; do
  c++ -std=c++11 -Isrc "$prueba" -o "$TMP/prueba"
  "$TMP/prueba" >/dev/null
  echo "   $prueba: bien"
done

echo "== Compilando"
"$PIO" run >"$TMP/pio.log" 2>&1 || { cat "$TMP/pio.log" >&2; fallo "no compila"; }

echo "== Publicando"
gh release create "v$NUEVA" "$BIN" --repo "$REPO" --title "Papotchi v$NUEVA" --notes "$NOTAS" --latest
PUBLICADA=si
echo "Hecho. En la placa: icono de WiFi y botón A para buscarla."
