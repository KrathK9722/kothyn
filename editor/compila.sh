#!/bin/bash
# Compila o editor e junta a página pronta na pasta "pronto".
set -e; cd "$(dirname "$0")"
emcmake cmake -S . -B compila -G Ninja; ninja -C compila; mkdir -p pronto
python3 empacota.py pronto/dados.bin; cp casca/* compila/motor.js compila/motor.wasm pronto/
