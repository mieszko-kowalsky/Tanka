#!/bin/sh
set -e

APP_NAME="Tanka"
PKG_NAME="tanka"
APP_SIG="x-vnd.Tanka"
VERSION="1.1.0"
REVISION="1"
ARCH="x86_64"

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
STAGE_DIR="${PROJECT_DIR}/.pkg_stage"
PKG_INFO="${PROJECT_DIR}/.PackageInfo.tmp"
OUT_PKG="${HOME}/${PKG_NAME}-${VERSION}-${REVISION}-${ARCH}.hpkg"

echo "==> 1. Kompilacja programu ${APP_NAME}..."
cd "$PROJECT_DIR"
make -j$(nproc)

BIN_PATH=$(find "$PROJECT_DIR"/objects.* -maxdepth 1 -type f -name "$APP_NAME" | head -n 1)
RSRC_PATH=$(find "$PROJECT_DIR"/objects.* -maxdepth 1 -type f -name "${APP_NAME}.rsrc" | head -n 1)

if [ -z "$BIN_PATH" ]; then
    echo "BŁĄD: Nie znaleziono skompilowanego pliku wykonywalnego $APP_NAME!"
    exit 1
fi

echo "==> 2. Przygotowanie katalogów pakietu i tłumaczeń..."
rm -rf "$STAGE_DIR" "$PKG_INFO" "$OUT_PKG"
mkdir -p "${STAGE_DIR}/apps/${APP_NAME}"
mkdir -p "${STAGE_DIR}/data/deskbar/menu/Applications"
mkdir -p "${STAGE_DIR}/data/locale/catalogs/${APP_SIG}"

cp "$BIN_PATH" "${STAGE_DIR}/apps/${APP_NAME}/${APP_NAME}"
strip "${STAGE_DIR}/apps/${APP_NAME}/${APP_NAME}"

# Ponowne podpięcie zasobów po strip i zapisanie ikony w atrybutach BFS
if [ -n "$RSRC_PATH" ]; then
    xres -o "${STAGE_DIR}/apps/${APP_NAME}/${APP_NAME}" "$RSRC_PATH"
    resattr -o "${STAGE_DIR}/apps/${APP_NAME}/${APP_NAME}" "$RSRC_PATH"
fi
mimeset -f "${STAGE_DIR}/apps/${APP_NAME}/${APP_NAME}"

# Kompilacja polskich tłumaczeń (.catkeys -> .catalog)
if [ -f "${PROJECT_DIR}/locales/pl.catkeys" ]; then
    linkcatkeys -s "application/${APP_SIG}" -l pl -o "${STAGE_DIR}/data/locale/catalogs/${APP_SIG}/pl.catalog" "${PROJECT_DIR}/locales/pl.catkeys"
fi

# Skrót w menu Deskbar (Applications -> Tanka)
ln -s "/boot/system/apps/${APP_NAME}/${APP_NAME}" "${STAGE_DIR}/data/deskbar/menu/Applications/${APP_NAME}"

echo "==> 3. Generowanie pliku .PackageInfo..."
cat << INFO > "$PKG_INFO"
name            ${PKG_NAME}
version         ${VERSION}-${REVISION}
architecture    ${ARCH}
summary         "Native Markdown notebook for Haiku"
description     "Tanka is a lightweight, native Markdown notebook for Haiku powered by SQLite FTS5 full-text search."
packager        "Mieszko Kowalsky <mieszko.kowalsky@gmail.com>"
vendor          "Mieszko Kowalsky"
licenses {
    "MIT"
}
copyrights {
    "2026 Mieszko Kowalsky"
}
provides {
    ${PKG_NAME} = ${VERSION}
    app:${APP_NAME} = ${VERSION}
}
requires {
    haiku
    lib:libsqlite3
}
INFO

echo "==> 4. Tworzenie pakietu ${OUT_PKG}..."
package create -i "$PKG_INFO" -C "$STAGE_DIR" "$OUT_PKG"

rm -rf "$STAGE_DIR" "$PKG_INFO"

echo ""
echo "Gotowe! Pakiet zapisany w: $OUT_PKG"
ls -lh "$OUT_PKG"
