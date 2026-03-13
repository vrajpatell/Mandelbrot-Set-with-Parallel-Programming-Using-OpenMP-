#!/usr/bin/env bash
set -euo pipefail

./scripts/build.sh
mkdir -p output

./build/mandelbrot_cli --mode serial --width 1000 --height 700 --max-iterations 900 --output output/serial.ppm
./build/mandelbrot_cli --mode parallel --threads 8 --schedule dynamic --chunk-size 8 --width 1000 --height 700 --max-iterations 900 --output output/parallel_dynamic.ppm
./build/mandelbrot_cli --mode parallel --threads 8 --schedule guided --chunk-size 16 --width 1000 --height 700 --max-iterations 900 --output output/parallel_guided.ppm
