# Mandelbrot Set with Parallel Programming using OpenMP

An educational project that combines:
- a native **C + OpenMP** Mandelbrot generator,
- a beginner-friendly **web UI** for experimentation,
- and a **Render-ready** deployment setup.

You can run the Mandelbrot generator in **serial** or **parallel** mode, change scheduling policies, and directly compare timings to understand OpenMP performance tradeoffs.

---

## Why Mandelbrot is a great parallel programming example

The Mandelbrot image is computed pixel-by-pixel. Each pixel:
1. maps to a complex number,
2. runs the same iterative formula,
3. produces a color based on escape iterations.

Because each pixel is independent, the workload is naturally data parallel. This makes Mandelbrot perfect for learning loop parallelism, scheduling, speedup, and CPU-bound optimization.

## What is OpenMP?

OpenMP is a standard API for shared-memory parallel programming in C/C++/Fortran. With simple pragmas (like `#pragma omp parallel for`), we can split loop iterations across CPU threads while keeping code readable.

## How Mandelbrot computation works (high level)

For each pixel coordinate `(x, y)`:
- map `(x, y)` to complex number `c`,
- iterate `z = z² + c` from `z = 0`,
- stop when `|z|² > 4` (escaped) or max iterations reached,
- color using the iteration count.

The resulting image is written as a **PPM** file (`P6` binary format), which is simple and fast to generate.

---

## Screenshots

> Add screenshots here after running locally/deployed app.

- Front page and controls: `docs/screenshots/front-page.png`
- Generated fractal + stats panel: `docs/screenshots/generated-fractal.png`
- Serial vs parallel comparison: `docs/screenshots/comparison.png`

---

## Project structure

```text
.
├── CMakeLists.txt
├── LICENSE
├── README.md
├── render.yaml
├── requirements.txt
├── output/
├── scripts/
│   ├── build.sh
│   └── run_examples.sh
├── src/
│   ├── cli_main.c
│   ├── mandelbrot.c
│   └── mandelbrot.h
└── web/
    ├── app.py
    ├── static/
    │   ├── css/styles.css
    │   └── js/app.js
    └── templates/index.html
```

---

## Local setup

### Prerequisites

- Linux/macOS (or WSL)
- C compiler with OpenMP support (e.g., GCC)
- CMake >= 3.16
- Python 3.10+

### Install Python dependencies

```bash
python -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

---

## Build and run (native CLI)

### Build

```bash
./scripts/build.sh
```

### Run in serial mode

```bash
./build/mandelbrot_cli \
  --mode serial \
  --width 1200 --height 800 \
  --max-iterations 1000 \
  --output output/serial.ppm
```

### Run in parallel mode

```bash
./build/mandelbrot_cli \
  --mode parallel \
  --threads 8 \
  --schedule dynamic \
  --chunk-size 8 \
  --width 1200 --height 800 \
  --max-iterations 1000 \
  --output output/parallel.ppm
```

### CLI arguments

- `--width`
- `--height`
- `--max-iterations`
- `--threads`
- `--output`
- `--mode=serial|parallel`
- `--schedule=static|dynamic|guided`
- `--chunk-size`
- `--json` (machine-readable output)

---

## Run the web app

```bash
python web/app.py
```

Open: `http://localhost:5000`

### API endpoints

- `GET /` -> UI
- `POST /api/generate` -> generate one fractal from selected settings
- `POST /api/compare` -> run serial and parallel back-to-back and report speedup

---

## Render deployment

This repo includes a root `render.yaml` for Blueprint deploys.

### Deploy steps

1. Push repository to GitHub.
2. In Render, create a new **Blueprint** and select this repo.
3. Render will use:
   - `buildCommand` to install Python deps and compile C/OpenMP binary,
   - `startCommand` to launch `python web/app.py`.
4. The app binds to Render's `PORT` via Flask configuration.

---

## How to experiment

- **Change iterations**: increase `--max-iterations` for more detail (and more compute time).
- **Change image size**: increase `--width` and `--height` for more pixels.
- **Change schedule type**: compare `static`, `dynamic`, `guided` in parallel mode.
- **Compare serial vs parallel**: use UI compare button or run CLI twice.
- **Vary thread count**: try `--threads 1,2,4,8,...` and observe scaling.

---

## Concepts learned

- **Data parallelism**: independent per-pixel computation.
- **Loop scheduling**: static/dynamic/guided tradeoffs.
- **Speedup**: ratio of serial time to parallel time.
- **CPU-bound workloads**: Mandelbrot spends time in arithmetic loops.
- **Memory/performance tradeoffs**: larger images increase memory and compute cost.

---

## Future improvements

- Add PNG export (via optional image library).
- Add interactive zoom/pan coordinates in UI.
- Add CSV benchmark export across multiple runs.
- Add animation mode for zoom videos.
- Add unit/integration tests for CLI arg parsing and API contracts.

---

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE).
