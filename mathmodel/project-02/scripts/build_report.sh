#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export PATH="/Library/TeX/texbin:$PATH"
BUILD_DIR="$(mktemp -d "${TMPDIR:-/tmp}/mathmodel-report.XXXXXX")"
trap 'rm -r "$BUILD_DIR"' EXIT

cd "$ROOT/docs/latex"
latexmk -xelatex -interaction=nonstopmode -halt-on-error \
  "-outdir=$BUILD_DIR" main.tex
mkdir -p "$ROOT/submission"
cp "$BUILD_DIR/main.pdf" \
  "$ROOT/submission/数学建模第二次上机报告_孙泽龙.pdf"
