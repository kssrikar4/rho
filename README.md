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
- **Run Quantum Chemistry**: Perform fast geometry optimizations and conformational searches (`xtb`), high-accuracy energies, frequencies, and thermochemistry (`Psi4`), and UV-Vis excited-state spectra (`PySCF`).
- **Visualize Results**: View 3D **HOMO/LUMO** orbitals and electron-density surfaces, animate vibrational modes, inspect IR and UV-Vis spectra, and export high-resolution PNG figures or CSV tables.
- **Keep Work Organized**: Save molecules and every calculation in a single project file, compare energies across conformers or methods, and share self-contained `.rho.zip` project archives.

## Installation & Usage

### 1. Download & Install

Download the installer for your operating system from the [Releases](https://github.com/kssrikar4/rho/releases) page:

- **Windows**: Run `rho-2026.1.1-win64.exe`
- **macOS**: Open `rho-2026.1.1-macos.dmg` and drag **rho** to **Applications**
- **Linux (Debian / Ubuntu)**: `sudo dpkg -i rho-2026.1.1-linux-x86_64.deb`
- **Linux (Fedora / RHEL)**: `sudo rpm -i rho-2026.1.1-linux-x86_64.rpm`

### 2. Basic Workflow

1. **Load a molecule**: Use **File → Import Molecule...** (`.pdb`, `.sdf`, `.mol`, `.xyz`), **Build from SMILES / InChI...** (`Ctrl+Shift+S`), or sketch directly in the left **Molecular Sketcher** panel.
2. **Run a calculation**: Press `Ctrl+Return` (**Calculate → New Calculation...**), select the calculation type (*Single-Point Energy*, *Geometry Optimization*, *Frequency & Thermochemistry*, *Gradient*, or *Excited States / UV-Vis*)—the appropriate quantum chemistry engine and `B3LYP/def2-SVP` (or `GFN2-xTB`) defaults are assigned automatically—and click **Run Calculation**.
3. **Inspect & export**: Explore **Orbitals** (including 3D HOMO/LUMO surfaces), **Vibrations / IR** (with 3D mode animation), **Opt History**, and **Excited States** in the right-hand **Calculation Results** panel. Right-click any plot or click **Save Plot...** to export PNG or CSV files.

Full step-by-step guides are available in the **[User Documentation](https://kssrikar4.github.io/rho/)**.

## Acknowledgements

rho builds on open-source scientific tools developed by the computational chemistry and biology communities: **[xtb](https://github.com/grimme-lab/xtb)** (Grimme Lab), **[Psi4](https://psicode.org/)**, **[PySCF](https://pyscf.org/)**, **[geomeTRIC](https://github.com/leeping/geomeTRIC)**, **[RDKit](https://www.rdkit.org/)**, **[Open Babel](https://openbabel.org/)**, **[ASE](https://wiki.fysik.dtu.dk/ase/)**, **[NumPy](https://numpy.org/)**, **[SciPy](https://scipy.org/)**, **[h5py](https://www.h5py.org/)**, **[Qt](https://www.qt.io/)**, and **[SQLite](https://www.sqlite.org/)**, with development assistance from **Google Antigravity** and **Gemini**. Electron density illustrations used in the application logo and banner are adapted from [r/Physics](https://www.reddit.com/r/Physics/comments/1921q3w/pretty_illustrations_of_electron_density_maps_in/) ([source archive](https://drive.google.com/drive/folders/1onAbei754JcZvMHkD2f5plhi0ve6Fxgm)).

## License

Licensed under the **MIT License** — see [LICENSE](LICENSE) for details.
