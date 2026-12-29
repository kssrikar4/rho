import json
import os
import platform
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import urllib.request


def detect_platform():
    sys_name = platform.system().lower()
    machine = platform.machine().lower()
    if sys_name == "linux":
        if machine in ("x86_64", "amd64"):
            return "linux-64"
        if machine in ("aarch64", "arm64"):
            return "linux-aarch64"
    elif sys_name == "darwin":
        if machine in ("arm64", "aarch64"):
            return "osx-arm64"
        if machine in ("x86_64", "amd64"):
            return "osx-64"
    return None


def data_root():
    xdg = os.environ.get("XDG_DATA_HOME")
    if xdg:
        return os.path.join(xdg, "rho")
    return os.path.join(os.path.expanduser("~"), ".local", "share", "rho")


def ensure_micromamba(plat, root_dir):
    existing = shutil.which("micromamba")
    if existing:
        return existing
    mm_dir = os.path.join(root_dir, "micromamba")
    mm_bin = os.path.join(mm_dir, "bin", "micromamba")
    if os.path.isfile(mm_bin):
        return mm_bin
    os.makedirs(mm_dir, exist_ok=True)
    url = f"https://micro.mamba.pm/api/micromamba/{plat}/latest"
    with tempfile.NamedTemporaryFile(suffix=".tar.bz2", delete=False) as tmp:
        tmp_path = tmp.name
    try:
        urllib.request.urlretrieve(url, tmp_path)
        with tarfile.open(tmp_path, "r:bz2") as tf:
            members = [m for m in tf.getmembers() if m.name == "bin/micromamba"]
            if not members:
                raise RuntimeError("bin/micromamba not found in archive")
            tf.extractall(mm_dir, members=members)
        os.chmod(mm_bin, os.stat(mm_bin).st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
    finally:
        if os.path.exists(tmp_path):
            os.remove(tmp_path)
    return mm_bin


def install_cp2k():
    plat = detect_platform()
    if plat is None:
        return {"ok": False, "error": "Prebuilt conda-forge CP2K is only available on Linux and macOS."}
    root_dir = data_root()
    prefix = os.path.join(root_dir, "engines", "cp2k")
    os.makedirs(os.path.dirname(prefix), exist_ok=True)
    try:
        mm_bin = ensure_micromamba(plat, root_dir)
        env = os.environ.copy()
        env["MAMBA_ROOT_PREFIX"] = os.path.join(root_dir, "micromamba_root")
        proc = subprocess.run(
            [
                mm_bin, "create", "-y",
                "-p", prefix,
                "-c", "conda-forge",
                "--override-channels",
                "cp2k",
            ],
            env=env,
            capture_output=True,
            text=True,
        )
        if proc.returncode != 0:
            return {"ok": False, "error": (proc.stderr or proc.stdout).strip()}
        for candidate in ("cp2k.ssmp", "cp2k.psmp", "cp2k"):
            exe = os.path.join(prefix, "bin", candidate)
            if os.path.isfile(exe):
                return {"ok": True, "executable": exe, "prefix": prefix}
        return {"ok": False, "error": "CP2K installed but executable not found in bin/."}
    except Exception as exc:
        return {"ok": False, "error": str(exc)}


if __name__ == "__main__":
    result = install_cp2k()
    json.dump(result, sys.stdout)
    sys.stdout.write("\n")
    sys.exit(0 if result.get("ok") else 1)
