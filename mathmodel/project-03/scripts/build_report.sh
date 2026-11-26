#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
PYTHON="${PYTHON:-$ROOT/.venv/bin/python}"
if [[ ! -x "$PYTHON" ]]; then PYTHON=python3; fi
if [[ "${1:-}" != "--report-only" ]]; then
  "$PYTHON" scripts/make_materials.py
fi
mkdir -p .build/latex submission
cd docs/latex
latexmk -xelatex -interaction=nonstopmode -halt-on-error \
  -outdir=../../.build/latex main.tex
cp ../../.build/latex/main.pdf \
  ../../submission/数学建模第三次上机报告_孙泽龙_20241003223.pdf
printf '\nReport generated in submission/.\n'
