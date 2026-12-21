#!/usr/bin/env python3
"""Parallel batch calculation & post-processing runner using ProcessPoolExecutor & ThreadPoolExecutor."""

from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor, as_completed
import json
import os
import subprocess
import sys
import tempfile
import time
from typing import Any, Dict, List


def _run_single_xtb_task(task: Dict[str, Any]) -> Dict[str, Any]:
    """Execute one xtb job in an isolated temporary directory."""
    t0 = time.perf_counter()
    task_id = task.get("id", "task")
    xyz_text = task["xyz"]
    args = task.get("args", ["--gfn", "2", "--sp"])
    xtb_exe = task.get("xtb_exe", "xtb")

    with tempfile.TemporaryDirectory(prefix="rho_batch_") as tmpdir:
        xyz_path = os.path.join(tmpdir, "input.xyz")
        with open(xyz_path, "w", encoding="utf-8") as f:
            f.write(xyz_text)

        env = os.environ.copy()
        env["OMP_NUM_THREADS"] = str(task.get("threads", 1))
        proc = subprocess.run(
            [xtb_exe, "input.xyz", *args],
            cwd=tmpdir,
            env=env,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
        )
        stdout_text = proc.stdout or ""
        stderr_text = proc.stderr or ""
        energy = None
        for line in stdout_text.splitlines():
            if "TOTAL ENERGY" in line and "Eh" in line:
                parts = line.split()
                for idx, tok in enumerate(parts):
                    if tok == "Eh" and idx > 0:
                        try:
                            energy = float(parts[idx - 1])
                        except ValueError:
                            pass
        return {
            "id": task_id,
            "ok": proc.returncode == 0 and energy is not None,
            "exit_code": proc.returncode,
            "energy_hartree": energy,
            "elapsed_s": round(time.perf_counter() - t0, 4),
            "error": stderr_text.strip() if proc.returncode != 0 else "",
        }


def _broaden_spectrum_chunk(chunk: Dict[str, Any]) -> List[float]:
    """Lorentzian/Gaussian broadening over a frequency/wavelength grid chunk."""
    import math

    peaks = chunk["peaks"]  # list of [center, intensity]
    grid = chunk["grid"]
    fwhm = float(chunk.get("fwhm", 20.0))
    gamma = fwhm / 2.0
    out = []
    for x in grid:
        val = 0.0
        for c, inten in peaks:
            dx = x - c
            val += inten * (gamma * gamma) / (dx * dx + gamma * gamma)
        out.append(val)
    return out


def run_batch_xtb(tasks: List[Dict[str, Any]], max_workers: int = 0) -> Dict[str, Any]:
    workers = max_workers if max_workers > 0 else min(len(tasks), os.cpu_count() or 2)
    workers = max(1, workers)
    results = []
    t0 = time.perf_counter()
    with ThreadPoolExecutor(max_workers=workers) as pool:
        futures = {pool.submit(_run_single_xtb_task, t): t.get("id") for t in tasks}
        for fut in as_completed(futures):
            results.append(fut.result())
    results.sort(key=lambda r: str(r["id"]))
    return {
        "ok": True,
        "workers": workers,
        "total_elapsed_s": round(time.perf_counter() - t0, 4),
        "results": results,
    }


def run_parallel_spectrum(peaks: List[List[float]], x_min: float, x_max: float,
                          n_points: int = 600, fwhm: float = 20.0,
                          max_workers: int = 4) -> Dict[str, Any]:
    step = (x_max - x_min) / max(1, n_points - 1)
    grid = [x_min + i * step for i in range(n_points)]
    chunk_size = max(1, (len(grid) + max_workers - 1) // max_workers)
    chunks = [
        {"peaks": peaks, "grid": grid[i:i + chunk_size], "fwhm": fwhm}
        for i in range(0, len(grid), chunk_size)
    ]
    y_vals: List[float] = []
    with ThreadPoolExecutor(max_workers=max_workers) as pool:
        for part in pool.map(_broaden_spectrum_chunk, chunks):
            y_vals.extend(part)
    return {"ok": True, "x": grid, "y": y_vals}


def main() -> int:
    try:
        req = json.load(sys.stdin)
        op = req.get("op")
        if op == "batch_xtb":
            res = run_batch_xtb(req["tasks"], int(req.get("max_workers", 0)))
        elif op == "broaden_spectrum":
            res = run_parallel_spectrum(
                req["peaks"],
                float(req["x_min"]),
                float(req["x_max"]),
                int(req.get("n_points", 600)),
                float(req.get("fwhm", 20.0)),
                int(req.get("max_workers", 4)),
            )
        else:
            res = {"ok": False, "error": f"Unknown operation: {op}"}
    except Exception as exc:
        res = {"ok": False, "error": str(exc)}

    json.dump(res, sys.stdout)
    return 0 if res.get("ok") else 1


if __name__ == "__main__":
    sys.exit(main())
