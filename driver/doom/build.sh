#!/usr/bin/env bash
set -euo pipefail

# O Makefile do driver conhece a API Assembly, input.c e as dependencias
# comuns ao projeto. Execute este script dentro de driver/ ou de qualquer pasta.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DRIVER_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
cd "$DRIVER_DIR"
make doom

echo "==> Build concluido: ${DRIVER_DIR}/doom_game"
