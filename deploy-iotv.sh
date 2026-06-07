#!/usr/bin/env bash
# deploy-iotv.sh  —  Script de deploy unificat IoT-Vertebrae board packages
# Jordi Binefa - Formació Professional
#
# Ús:
#   ./deploy-iotv.sh s3     1.0.22    # package ESP32-S3
#   ./deploy-iotv.sh legacy 1.0.1     # package ESP32 legacy
#
# El script:
#   1. Valida els arguments
#   2. Actualitza la versió al board.txt
#   3. Elimina el ZIP anterior i en genera un de nou
#   4. Calcula SHA-256 i mida del ZIP
#   5. Actualitza el JSON d'índex (versió, sha256, size, url)
#   6. Verifica que el JSON és vàlid
#   7. Mostra un resum

set -euo pipefail

# ---------------------------------------------------------------------------
# Arguments
# ---------------------------------------------------------------------------
VARIANT="${1:-}"
VERSION="${2:-}"

if [[ -z "$VARIANT" || -z "$VERSION" ]]; then
    echo "Ús: $0 {s3|legacy} <versió>"
    echo "  Ex: $0 s3 1.0.22"
    echo "  Ex: $0 legacy 1.0.1"
    exit 1
fi

# ---------------------------------------------------------------------------
# Configuració per variant
# ---------------------------------------------------------------------------
BASE_DIR="$(cd "$(dirname "$0")" && pwd)"

case "$VARIANT" in
    s3)
        PKG_NAME="iot-vertebrae"
        PKG_DIR="$BASE_DIR/board-src/iot-vertebrae"
        WWW_DIR="$BASE_DIR/www/arduino/iot-vertebrae"
        ZIP_BASE="iot-vertebrae-${VERSION}"
        JSON_FILE="$WWW_DIR/package_iotv_index.json"
        ARCHIVE_KEY="IoTVertebrae:esp32"
        BASE_URL="https://iotv.binefa.cat/arduino/iot-vertebrae"
        ;;
    legacy)
        PKG_NAME="iot-vertebrae-legacy"
        PKG_DIR="$BASE_DIR/board-src-legacy/iot-vertebrae-legacy"
        WWW_DIR="$BASE_DIR/www/arduino/iot-vertebrae-legacy"
        ZIP_BASE="iot-vertebrae-legacy-${VERSION}"
        JSON_FILE="$WWW_DIR/package_iotv_legacy_index.json"
        ARCHIVE_KEY="IoTVertebrae-legacy:esp32"
        BASE_URL="https://iotv.binefa.cat/arduino/iot-vertebrae-legacy"
        ;;
    *)
        echo "Error: variant desconeguda '$VARIANT'. Usa 's3' o 'legacy'."
        exit 1
        ;;
esac

ZIP_NAME="${ZIP_BASE}.zip"
ZIP_PATH="$WWW_DIR/$ZIP_NAME"

echo "=== Deploy IoT-Vertebrae ($VARIANT) versió $VERSION ==="
echo "  PKG_DIR : $PKG_DIR"
echo "  WWW_DIR : $WWW_DIR"
echo "  ZIP     : $ZIP_NAME"
echo ""

# ---------------------------------------------------------------------------
# 1. Verificar que el directori font existeix
# ---------------------------------------------------------------------------
if [[ ! -d "$PKG_DIR" ]]; then
    echo "Error: no s'ha trobat el directori font: $PKG_DIR"
    exit 1
fi

# ---------------------------------------------------------------------------
# 2. Actualitzar la versió a boards.txt (línia version=)
# ---------------------------------------------------------------------------
BOARDS_TXT="$PKG_DIR/boards.txt"
if [[ -f "$BOARDS_TXT" ]]; then
    # Substitueix qualsevol línia "version=X.Y.Z" per la nova versió
    sed -i "s/^version=.*/version=${VERSION}/" "$BOARDS_TXT"
    echo "[1] boards.txt actualitzat: version=${VERSION}"
else
    echo "[1] Avís: no s'ha trobat boards.txt a $PKG_DIR (es continua)"
fi

# ---------------------------------------------------------------------------
# 3. Generar ZIP (eliminar l'anterior primer per evitar fitxers obsolets)
# ---------------------------------------------------------------------------
mkdir -p "$WWW_DIR"
rm -f "$ZIP_PATH"

# El ZIP ha de contenir el directori arrel amb el nom correcte
PARENT_DIR="$(dirname "$PKG_DIR")"
PKG_DIRNAME="$(basename "$PKG_DIR")"
TMP_DIR=$(mktemp -d)
cp -r "$PKG_DIR" "$TMP_DIR/$ZIP_BASE"
(cd "$TMP_DIR" && zip -r "$ZIP_PATH" "$ZIP_BASE" -x "*.DS_Store" -x "__MACOSX/*")
rm -rf "$TMP_DIR"
echo "[3] ZIP generat: $ZIP_PATH"

# ---------------------------------------------------------------------------
# 4. SHA-256 i mida
# ---------------------------------------------------------------------------
SHA256=$(sha256sum "$ZIP_PATH" | awk '{print $1}')
SIZE=$(stat -c%s "$ZIP_PATH")
echo "[4] sha256: $SHA256"
echo "[4] size  : $SIZE bytes"

# ---------------------------------------------------------------------------
# 5. Actualitzar el JSON d'índex amb python3 (per evitar sed sobre JSON)
# ---------------------------------------------------------------------------
python3 - "$JSON_FILE" "$VERSION" "$SHA256" "$SIZE" "${BASE_URL}/${ZIP_NAME}" <<'PYEOF'
import sys, json

json_path, version, sha256, size, url = sys.argv[1:]
size = int(size)

with open(json_path) as f:
    idx = json.load(f)

# Troba el primer package (n'hi ha d'haver un de sol per fitxer)
pkg = idx["packages"][0]
platform = pkg["platforms"][0]

platform["version"]  = version
platform["checksum"] = f"SHA-256:{sha256}"
platform["size"]     = str(size)
platform["url"]      = url

# Actualitza també archiveFileName
platform["archiveFileName"] = url.split("/")[-1]

with open(json_path, "w") as f:
    json.dump(idx, f, indent=2, ensure_ascii=False)
    f.write("\n")

print(f"[5] JSON actualitzat: {json_path}")
PYEOF

# ---------------------------------------------------------------------------
# 6. Verificar JSON vàlid
# ---------------------------------------------------------------------------
python3 -c "import json,sys; json.load(open(sys.argv[1])); print('[6] JSON vàlid')" "$JSON_FILE"

# ---------------------------------------------------------------------------
# 7. Resum
# ---------------------------------------------------------------------------
echo ""
echo "=== Deploy completat ==="
echo "  Versió  : $VERSION"
echo "  ZIP     : $ZIP_PATH"
echo "  sha256  : $SHA256"
echo "  size    : $SIZE bytes"
echo "  URL ZIP : ${BASE_URL}/${ZIP_NAME}"
echo "  JSON    : $JSON_FILE"
echo ""
echo "Pròxims passos:"
echo "  1. Verifica localment amb arduino-cli que el package s'instal·la"
echo "  2. Compila els exemples per confirmar que no hi ha errors"
echo "  3. Fes git commit i git push si el repo és versionar"
