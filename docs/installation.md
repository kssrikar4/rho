# Getting Started & Installation

**rho** ships as a self-contained desktop application. The core scientific engines (**xtb**, **Psi4**, **PySCF**) and chemistry utilities are bundled inside the package, so no separate Python environment is required.

## Installing Prebuilt Releases (`v2027.0.0`)

### Linux (Debian / Ubuntu)

**Direct install:**

```bash
sudo apt install ./rho-2027.0.0-linux-x86_64.deb
rho
```

**APT repository (hosted on GitHub Releases):**

```bash
echo "deb [trusted=yes] https://github.com/kssrikar4/rho/releases/download/v2027.0.0 ./" | sudo tee /etc/apt/sources.list.d/rho.list
sudo apt update
sudo apt install rho
```

### Linux (Fedora / RHEL / openSUSE)

**Direct install:**

```bash
sudo rpm -i rho-2027.0.0-linux-x86_64.rpm
rho
```

**DNF / RPM repository (metadata hosted on GitHub Pages, packages on GitHub Releases):**

```bash
sudo curl -fsSL https://kssrikar4.github.io/rho/rpm/rho.repo -o /etc/yum.repos.d/rho.repo
sudo dnf install rho
```

### Linux (Portable Tarball — CPU)

```bash
tar -xzf rho-2027.0.0-linux-x86_64.tar.gz
./rho-2027.0.0-linux-x86_64/bin/rho
```

### Linux ARM64 (`aarch64` — Debian / Ubuntu / Fedora / Portable)

```bash
sudo apt install ./rho-2027.0.0-linux-arm64.deb
sudo rpm -i rho-2027.0.0-linux-arm64.rpm
tar -xzf rho-2027.0.0-linux-arm64.tar.gz
```

*(Also indexed in the APT and DNF/RPM repositories above for automatic architecture selection via `apt install rho` or `dnf install rho`.)*

### Linux — NVIDIA CUDA GPU

- **Debian / Ubuntu (lightweight installer — downloads CUDA 12 libraries via bundled `pip` during install):**

```bash
sudo apt install ./rho-2027.0.0-linux-x86_64-gpu.deb
rho
```

- **Fedora / RHEL / openSUSE (lightweight installer — downloads CUDA 12 libraries via bundled `pip` during install):**

```bash
sudo rpm -i rho-2027.0.0-linux-x86_64-gpu.rpm
rho
```

- **Portable Offline Tarball (includes bundled `cupy-cuda12x` and `gpu4pyscf-cuda12x`, split to fit GitHub's 2 GiB limit):**

```bash
cat rho-2027.0.0-linux-x86_64-gpu.tar.gz.part* > rho-2027.0.0-linux-x86_64-gpu.tar.gz
tar -xzf rho-2027.0.0-linux-x86_64-gpu.tar.gz
./rho-2027.0.0-linux-x86_64-gpu/bin/rho
```

### Windows

- **Installer**: Run `rho-2027.0.0-win64.exe` from the Releases page and launch **rho** from the Start Menu or Desktop shortcut.
- **Portable Archive**: Extract `rho-2027.0.0-win64.zip` and run `bin\rho.exe`.

### macOS

- Open `rho-2027.0.0-macos.dmg`, drag **rho.app** to **Applications**, and launch it.

### Optional CP2K Engine (Full DFT AIMD)

For transition-metal and open-shell ab initio molecular dynamics (`CP2K`), **rho** provides a helper installer (`rho_worker/install_cp2k.py`) that places the engine under `~/.local/share/rho/engines/cp2k/bin/`. **rho** automatically detects `cp2k.ssmp`, `cp2k.psmp`, or `cp2k` in that location or on `PATH`.

## Building from Source

### Prerequisites

- **C++20 compiler** (GCC 11+, Clang 14+, or MSVC 2022)
- **CMake** (3.24+) and **Ninja**
- **Qt 6** (`Core`, `Widgets`, `OpenGL`, `OpenGLWidgets`, `Sql`, `Test`)
- **SQLite 3** (`libsqlite3-dev` on Debian/Ubuntu, or via `conda-forge`)
- **Python 3.11 scientific runtime** (recommended via `micromamba` or `conda`)

### 1. Clone the Repository

```bash
git clone https://github.com/kssrikar4/rho.git
cd rho
```

### 2. Create the Bundled Scientific Runtime

#### Linux & macOS

```bash
micromamba create -p ./runtime -y -f environment.yml
```

#### Windows (PowerShell / Git Bash)

```bash
micromamba create -p ./runtime -y -c conda-forge \
  python=3.11 sqlite xtb psi4 "pyscf>=2.15" libgomp rdkit openbabel ase numpy scipy h5py geometric
micromamba create -p ./mkl26 -y -c conda-forge "mkl>=2026" --no-deps
cp ./mkl26/Library/bin/*.3.dll ./runtime/Lib/site-packages/pyscf/lib/
rm -rf ./mkl26
```

### 3. Configure, Build & Validate

The automated test suite includes unit, UI, engine, and scientific validation tests (`test_science`: unit round-trips, Kabsch RMSD invariance, offscreen plot checks, water `xtb` Opt/Freq/MD, `PySCF`–`Psi4` cross-engine agreement, nitrobenzene UV-Vis, and SMD solvation stabilization).

#### Linux

```bash
sudo apt install cmake ninja-build g++ qt6-base-dev libqt6opengl6-dev libsqlite3-dev libgl-dev
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j $(nproc)
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
./build/rho
```

#### Windows (Developer PowerShell for VS 2022)

```powershell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$PWD\runtime\Library;$env:Qt6_DIR"
cmake --build build
.\build\rho.exe
```

#### macOS

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/runtime;$Qt6_DIR"
cmake --build build
./build/rho
```

## Workspace Overview

The application uses a single top menu bar around the central **3D Molecular Viewport** with five dockable panels:

- **Project Explorer & Molecular Sketcher (Left)**: Browse saved project structures, select elements, build bonds, and insert templates.
- **Molecular Inspector & Calculation Results (Right)**: Edit molecular formula properties, charge, spin multiplicity, coordinates, and inspect calculation outputs.
- **Console & Job Monitor (Bottom)**: Live status messages, timing, and diagnostics.
- **Restoring Closed Panels**: Use **View → Panels** to toggle any individual dock or choose **View → Panels → Show All Panels**.
- **Multiple Windows**: Use **File → New Window** (`Ctrl+Shift+N`) to open independent **rho** instances side by side.
- **Stopping an Active Job**: Press **`Ctrl+.`**, use **Calculate → Stop / Cancel Calculation**, or click **Stop Calculation (Ctrl+.)** in the status bar.
- **Display Options**: Use the **View** menu to switch between **Ball & Stick**, **Stick**, and **Space-Fill (vdW)** styles, toggle **Atom Labels**, or switch between **Dark** and **Light** themes.
