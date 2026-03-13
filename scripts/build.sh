#!/usr/bin/env bash
set -euo pipefail

cmake -S . -B build
cmake --build build --config Release

echo "Built ./build/mandelbrot_cli"
