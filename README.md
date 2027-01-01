# rho (ρ)

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?style=flat-square&logo=qt&logoColor=white)
![xtb](https://img.shields.io/badge/xtb-GFN--xTB-4A5568?style=flat-square)
![Psi4](https://img.shields.io/badge/Psi4-Ab%20Initio%20%2F%20DFT-4A5568?style=flat-square)
![PySCF](https://img.shields.io/badge/PySCF-DFT%20%2F%20TD--DFT-4A5568?style=flat-square)
![RDKit](https://img.shields.io/badge/RDKit-Cheminformatics-38A169?style=flat-square)
![Open Babel](https://img.shields.io/badge/Open%20Babel-File%20Formats-2B6CB0?style=flat-square)

**rho (ρ)** is a desktop molecular modeling and quantum chemistry application designed for chemists, biochemists, and structural biologists. Pre-packaged application with no command-line setup required.

<img width="1584" height="396" alt="rho_linkedin_banner" src="https://github.com/user-attachments/assets/12c18b5a-f622-442d-a556-1a8156b9a422" />

*Electron density animation adapted from [r/Physics](https://www.reddit.com/r/Physics/comments/1921q3w/pretty_illustrations_of_electron_density_maps_in/).*

## What You Can Do

- **Build & Import Structures**: Sketch molecules in 3D, generate 3D conformations directly from **SMILES** or **InChI**, or open `.pdb`, `.sdf`, `.mol`, `.mol2`, `.cif`, and `.xyz` files.
- **Edit Geometries Precisely**: Adjust bond lengths, bond angles, and torsion (dihedral) angles, assign isotopes or fragments, and freeze selected atoms during optimizations.
- **Run Quantum Chemistry & Dynamics**: Perform single-point energies, geometry optimizations, frequencies, thermochemistry, excited-state UV-Vis spectra, implicit solvation (**ALPB**, **CPCM**, **SMD**), and adaptive molecular dynamics (**GFN2-xTB** and optional **CP2K** DFT AIMD) with one-click defaults.
- **Visualize Results**: View 3D **HOMO/LUMO**, electron-density, and 3-color **NCI (RDG)** isosurfaces; animate vibrational modes; inspect labeled **MO / Total DOS**, **IR**, **UV-Vis**, **NCI scatter**, and **Kabsch-aligned MD RMSD** plots; and export high-resolution PNG figures or CSV tables.
- **Keep Work Organized**: Open multiple windows side by side (`Ctrl+Shift+N`), stop running jobs anytime (`Ctrl+.`), save molecules and calculations in a single project file, rank complex stability and interaction energies, and share self-contained `.rho.zip` project archives.

## Installation & Usage

### 1. Download & Install

Download the installer for your operating system from the [Releases](https://github.com/kssrikar4/rho/releases) page:

- **Windows**: Run `rho-2027.0.0-win64.exe`
- **macOS**: Open `rho-2027.0.0-macos.dmg` and drag **rho** to **Applications**
- **Linux (Debian / Ubuntu — CPU / GPU)**: `sudo dpkg -i rho-2027.0.0-linux-x86_64.deb` (or `rho-2027.0.0-linux-x86_64-gpu.deb`)
- **Linux (APT repo)**: `echo "deb [trusted=yes] https://github.com/kssrikar4/rho/releases/download/v2027.0.0 ./" | sudo tee /etc/apt/sources.list.d/rho.list && sudo apt update && sudo apt install rho`
- **Linux (Fedora / RHEL — CPU / GPU)**: `sudo rpm -i rho-2027.0.0-linux-x86_64.rpm` (or `rho-2027.0.0-linux-x86_64-gpu.rpm`)
- **Linux (DNF / RPM repo)**: `sudo curl -fsSL https://kssrikar4.github.io/rho/rpm/rho.repo -o /etc/yum.repos.d/rho.repo && sudo dnf install rho`
- **Linux ARM64 (`aarch64`)**: `sudo dpkg -i rho-2027.0.0-linux-arm64.deb` / `sudo rpm -i rho-2027.0.0-linux-arm64.rpm` (also available via APT/DNF repos)
- **Linux (Offline NVIDIA CUDA GPU tarball)**: `cat rho-2027.0.0-linux-x86_64-gpu.tar.gz.part* > rho-2027.0.0-linux-x86_64-gpu.tar.gz && tar -xzf rho-2027.0.0-linux-x86_64-gpu.tar.gz`

### 2. Basic Workflow

1. **Load a molecule**: Use **File → Import Molecule...** (`.pdb`, `.sdf`, `.mol`, `.xyz`), **Build from SMILES / InChI...** (`Ctrl+Shift+S`), or sketch directly in the left **Molecular Sketcher** panel.
2. **Run a calculation**: Press `Ctrl+Return` (**Calculate → New Calculation...**), select the calculation type (*Single-Point Energy*, *Geometry Optimization*, *Frequency & Thermochemistry*, *Gradient*, *Excited States / UV-Vis*, or *Molecular Dynamics*)—the appropriate engine and defaults (including adaptive **Dynamics Tier** routing for MD) are assigned automatically—and click **Run Calculation**. Stop active jobs with `Ctrl+.` or the status bar **Stop Calculation** button.
3. **Inspect & export**: Explore **Orbitals** (including **Total DOS** and 3D HOMO/LUMO/NCI surfaces), **Vibrations / IR** (with 3D mode animation), **Opt History**, **Excited States**, **NCI (RDG)**, and **MD / RMSD** in the right-hand **Calculation Results** panel. Right-click any plot or click **Save Plot...** to export PNG or CSV files.

Full step-by-step guides are available in the **[User Documentation](https://kssrikar4.github.io/rho/)**.

## Acknowledgements

rho builds on open-source scientific tools developed by the computational chemistry and biology communities: **[xtb](https://github.com/grimme-lab/xtb)** (Grimme Lab), **[Psi4](https://psicode.org/)**, **[PySCF](https://pyscf.org/)**, **[geomeTRIC](https://github.com/leeping/geomeTRIC)**, **[RDKit](https://www.rdkit.org/)**, **[Open Babel](https://openbabel.org/)**, **[ASE](https://wiki.fysik.dtu.dk/ase/)**, **[NumPy](https://numpy.org/)**, **[SciPy](https://scipy.org/)**, **[h5py](https://www.h5py.org/)**, **[Qt](https://www.qt.io/)**, and **[SQLite](https://www.sqlite.org/)**, with development assistance from **Google Antigravity** and **Gemini**. Electron density illustrations used in the application logo and banner are adapted from [r/Physics](https://www.reddit.com/r/Physics/comments/1921q3w/pretty_illustrations_of_electron_density_maps_in/) ([source archive](https://drive.google.com/drive/folders/1onAbei754JcZvMHkD2f5plhi0ve6Fxgm)).

## License

Licensed under the **MIT License** — see [LICENSE](LICENSE) for details.
