# Getting Started & Installation

**rho** ships as a self-contained desktop application. All required scientific engines (**xtb**, **Psi4**, **PySCF**) and chemistry tools are bundled inside the application package—you do not need to install or configure Python separately.

## Installing rho

### Linux (Debian / Ubuntu)

```bash
sudo apt install ./rho-2026.1.1-linux-x86_64.deb
rho
```

### Linux (Fedora / RHEL / openSUSE)

```bash
sudo rpm -i rho-2026.1.1-linux-x86_64.rpm
rho
```

### Linux (Portable Tarball)

```bash
tar -xzf rho-2026.1.1-linux-x86_64.tar.gz
./rho-2026.1.1-linux-x86_64/bin/rho
```

### Windows

- **Installer**: Run `rho-2026.1.1-win64.exe` from the Releases page and launch **rho** from the Start Menu or Desktop shortcut.
- **Portable Archive**: Extract `rho-2026.1.1-win64.zip` and run `bin\rho.exe`.

### macOS

- Open `rho-2026.1.1-macos.dmg`, drag **rho.app** to **Applications**, and launch it.

## Building from Source

### Prerequisites

- **C++20 compiler** (GCC 11+, Clang 14+, or MSVC 2022)
- **CMake** (3.22+) and **Ninja**
- **Qt 6** (`Core`, `Gui`, `Widgets`, `OpenGL`, `OpenGLWidgets`, `Test`)
- **SQLite 3** (`libsqlite3-dev` on Debian/Ubuntu, or via `conda-forge`)
- **Python 3.11 scientific runtime** (recommended via `micromamba` or `conda` from `conda-forge`)

### 1. Clone the Repository

```bash
git clone https://github.com/kssrikar4/rho.git
cd rho
```

### 2. Create the Bundled Scientific Runtime

#### Linux & macOS

```bash
micromamba create -p ./runtime -y -c conda-forge \
  python=3.11 sqlite xtb psi4 pyscf rdkit openbabel ase numpy scipy h5py geometric
```

#### Windows (PowerShell / Git Bash)

```bash
micromamba create -p ./runtime -y -c conda-forge \
  python=3.11 sqlite xtb psi4 pyscf libgomp rdkit openbabel ase numpy scipy h5py geometric
micromamba create -p ./mkl26 -y -c conda-forge "mkl>=2026" --no-deps
cp ./mkl26/Library/bin/*.3.dll ./runtime/Lib/site-packages/pyscf/lib/
rm -rf ./mkl26
```

### 3. Configure, Build & Test

#### Linux

```bash
sudo apt install cmake ninja-build g++ qt6-base-dev libqt6opengl6-dev libsqlite3-dev libgl-dev
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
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

The main window is organized into four panels around the central **3D Molecular Viewport**:

- **Left Panel (Molecular Sketcher & Project Explorer)**: One-click tools for building molecules, selecting elements, inserting templates, and browsing saved molecules in your project.
- **Right Panel (Molecular Inspector & Calculation Results)**: View molecular formula, molar mass, charge, spin multiplicity, editable atom coordinates, and all parsed calculation outputs.
- **Bottom Panel (Console & Job Monitor)**: Live status messages, calculation timing, and error notifications.
- **View Menu**: Switch between **Ball & Stick**, **Stick**, and **Space-Fill (vdW)** styles, toggle **Atom Labels**, or switch between **Dark** and **Light** themes.
