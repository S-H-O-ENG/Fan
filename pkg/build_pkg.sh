#!/usr/bin/env bash
set -euo pipefail

# Packages pkg/stage/eboot.bin + sce_sys assets into an installable PS4 fake .pkg.
# Requires: PkgTool.Core (from LibOrbisPkg) in PATH or PKGTOOL env var.

PKGTOOL="${PKGTOOL:-PkgTool.Core}"
STAGE_DIR="pkg/stage"
SCE_SYS_DIR="${STAGE_DIR}/sce_sys"
OUT_DIR="build/pkg_out"
GP4_FILE="${OUT_DIR}/ps4-fan-control.gp4"

TITLE_ID="PSFC00001"
CONTENT_ID="IV0000-PSFC00001_00-PS4FANCTRL000001"
TITLE="PS4 Fan Control (Offline)"
APP_VER="02.00"
PASSCODE="00000000000000000000000000000000"

if [[ ! -f "${STAGE_DIR}/eboot.bin" ]]; then
  echo "ERROR: Falta ${STAGE_DIR}/eboot.bin. Ejecuta primero: make -f Makefile.orbis eboot" >&2
  exit 1
fi

if ! command -v "${PKGTOOL}" >/dev/null 2>&1; then
  echo "ERROR: No se encontro '${PKGTOOL}' (LibOrbisPkg)." >&2
  exit 1
fi

mkdir -p "${SCE_SYS_DIR}" "${OUT_DIR}"

# Generate param.sfo
SFO_FILE="${SCE_SYS_DIR}/param.sfo"
"${PKGTOOL}" sfo_new "${SFO_FILE}"
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" APP_TYPE --type Integer --maxsize 4 --value 1
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" APP_VER --type Utf8 --maxsize 8 --value "${APP_VER}"
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" ATTRIBUTE --type Integer --maxsize 4 --value 0
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" CATEGORY --type Utf8 --maxsize 4 --value "gd"
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" CONTENT_ID --type Utf8 --maxsize 48 --value "${CONTENT_ID}"
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" SYSTEM_VER --type Integer --maxsize 4 --value 0
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" TITLE --type Utf8 --maxsize 128 --value "${TITLE}"
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" TITLE_ID --type Utf8 --maxsize 12 --value "${TITLE_ID}"
"${PKGTOOL}" sfo_setentry "${SFO_FILE}" VERSION --type Utf8 --maxsize 8 --value "${APP_VER}"

# Optional icon check (recommended: 512x512 24-bit PNG)
if [[ ! -f "${SCE_SYS_DIR}/icon0.png" && -f "pkg/sce_sys/icon0.png" ]]; then
  cp "pkg/sce_sys/icon0.png" "${SCE_SYS_DIR}/icon0.png"
fi

# Stage bundled offline fan payloads (Fan/*.bin -> /app0/assets/fan/*.bin)
FAN_SRC_DIR="Fan"
FAN_STAGE_DIR="${STAGE_DIR}/assets/fan"
FAN_BINS=(
  "fan50.bin"
  "fan55.bin"
  "fan60.bin"
  "fan65.bin"
  "fan70.bin"
  "fan75.bin"
  "fan80.bin"
  "fanDefault.bin"
)

mkdir -p "${FAN_STAGE_DIR}"
for bin_name in "${FAN_BINS[@]}"; do
  if [[ ! -f "${FAN_SRC_DIR}/${bin_name}" ]]; then
    echo "ERROR: Falta asset requerido: ${FAN_SRC_DIR}/${bin_name}" >&2
    exit 1
  fi
  cp -f "${FAN_SRC_DIR}/${bin_name}" "${FAN_STAGE_DIR}/${bin_name}"
done

# Generate GP4 project manifest directly (PkgTool.Core has no gp4_proj_create verb)
{
  cat <<EOF
<?xml version="1.0" encoding="utf-8" standalone="yes"?>
<psproject fmt="gp4" version="1000">
  <volume>
    <volume_type>pkg_ps4_app</volume_type>
    <volume_id>PS4VOLUME</volume_id>
    <volume_ts>2026-01-01 00:00:00</volume_ts>
    <package content_id="${CONTENT_ID}" passcode="${PASSCODE}" storage_type="digital50" app_type="full"/>
    <chunk_info chunk_count="1" scenario_count="1">
      <chunks>
        <chunk id="0" layer_no="0" label="Default"/>
      </chunks>
      <scenarios default_id="0">
        <scenario id="0" type="sp" initial_chunk_count="1" label="Default">0</scenario>
      </scenarios>
    </chunk_info>
  </volume>
  <files img_no="0">
    <file targ_path="eboot.bin" orig_path="pkg/stage/eboot.bin"/>
    <file targ_path="sce_sys/param.sfo" orig_path="pkg/stage/sce_sys/param.sfo"/>
EOF
  if [[ -f "${SCE_SYS_DIR}/icon0.png" ]]; then
    echo '    <file targ_path="sce_sys/icon0.png" orig_path="pkg/stage/sce_sys/icon0.png"/>'
  fi
  for bin_name in "${FAN_BINS[@]}"; do
    echo "    <file targ_path=\"assets/fan/${bin_name}\" orig_path=\"pkg/stage/assets/fan/${bin_name}\"/>"
  done
  cat <<EOF
  </files>
</psproject>
EOF
} > "${GP4_FILE}"

# Build final fake .pkg
"${PKGTOOL}" pkg_build "${GP4_FILE}" "${OUT_DIR}"
echo "PKG generado en: ${OUT_DIR}/"
