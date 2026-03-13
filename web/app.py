import json
import os
import subprocess
import time
import uuid
from pathlib import Path

from flask import Flask, jsonify, render_template, request, send_from_directory

BASE_DIR = Path(__file__).resolve().parents[1]
BUILD_DIR = BASE_DIR / "build"
OUTPUT_DIR = BASE_DIR / "output"
CLI_BINARY = BUILD_DIR / "mandelbrot_cli"

app = Flask(__name__, template_folder="templates", static_folder="static")


def ensure_cli_binary() -> None:
    """Build the C/OpenMP CLI once if it does not exist yet."""
    if CLI_BINARY.exists():
        return

    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cmake", "-S", str(BASE_DIR), "-B", str(BUILD_DIR)], check=True)
    subprocess.run(["cmake", "--build", str(BUILD_DIR), "--config", "Release"], check=True)


def clamp_int(value, default, minimum, maximum):
    try:
        parsed = int(value)
    except (TypeError, ValueError):
        parsed = default
    return max(minimum, min(maximum, parsed))


def parse_payload(payload):
    mode = payload.get("mode", "parallel")
    if mode not in ("serial", "parallel"):
        mode = "parallel"

    schedule = payload.get("schedule", "dynamic")
    if schedule not in ("static", "dynamic", "guided"):
        schedule = "dynamic"

    return {
        "width": clamp_int(payload.get("width"), 1200, 100, 4096),
        "height": clamp_int(payload.get("height"), 800, 100, 4096),
        "max_iterations": clamp_int(payload.get("max_iterations"), 1000, 50, 5000),
        "threads": clamp_int(payload.get("threads"), 4, 1, 64),
        "chunk_size": clamp_int(payload.get("chunk_size"), 8, 1, 1024),
        "mode": mode,
        "schedule": schedule,
    }


def run_cli(config):
    ensure_cli_binary()
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    filename = f"mandelbrot_{config['mode']}_{uuid.uuid4().hex[:10]}.ppm"
    output_file = OUTPUT_DIR / filename

    cmd = [
        str(CLI_BINARY),
        "--json",
        "--width",
        str(config["width"]),
        "--height",
        str(config["height"]),
        "--max-iterations",
        str(config["max_iterations"]),
        "--mode",
        config["mode"],
        "--schedule",
        config["schedule"],
        "--chunk-size",
        str(config["chunk_size"]),
        "--threads",
        str(config["threads"]),
        "--output",
        str(output_file),
    ]

    started = time.time()
    proc = subprocess.run(cmd, text=True, capture_output=True)
    elapsed = time.time() - started

    if proc.returncode != 0:
        raise RuntimeError(proc.stderr.strip() or "Failed to execute mandelbrot_cli")

    cli_json = json.loads(proc.stdout.strip().splitlines()[-1])
    cli_json["wall_clock_seconds"] = elapsed
    cli_json["image_url"] = f"/generated/{filename}"
    return cli_json


@app.get("/")
def index():
    return render_template("index.html")


@app.get("/generated/<path:filename>")
def generated_file(filename):
    return send_from_directory(OUTPUT_DIR, filename)


@app.post("/api/generate")
def generate():
    payload = request.get_json(silent=True) or {}
    config = parse_payload(payload)

    try:
        result = run_cli(config)
        return jsonify({"status": "ok", "result": result})
    except Exception as exc:
        return jsonify({"status": "error", "message": str(exc)}), 500


@app.post("/api/compare")
def compare():
    payload = request.get_json(silent=True) or {}
    base = parse_payload(payload)

    serial_cfg = dict(base)
    serial_cfg["mode"] = "serial"
    serial_cfg["threads"] = 1

    parallel_cfg = dict(base)
    parallel_cfg["mode"] = "parallel"

    try:
        serial_result = run_cli(serial_cfg)
        parallel_result = run_cli(parallel_cfg)
        speedup = serial_result["execution_time_seconds"] / parallel_result["execution_time_seconds"]

        return jsonify(
            {
                "status": "ok",
                "serial": serial_result,
                "parallel": parallel_result,
                "speedup": speedup,
            }
        )
    except Exception as exc:
        return jsonify({"status": "error", "message": str(exc)}), 500


if __name__ == "__main__":
    port = int(os.environ.get("PORT", "5000"))
    app.run(host="0.0.0.0", port=port, debug=False)
