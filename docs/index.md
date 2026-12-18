# Welcome to rho (ρ)

**rho (ρ)** is a desktop computational chemistry workspace for building 3D molecules, running quantum chemistry calculations, and inspecting electronic, vibrational, and optical properties in one place.

## What You Can Do in rho

- **Build & Prepare Molecules**: Sketch atoms and bonds directly in 3D, load templates (`Water`, `Methane`, `Benzene`), import structures (`XYZ`, `MOL`, `SDF`, `PDB`, `CIF`, `MOL2`), or generate 3D geometries from `SMILES` and `InChI`.
- **Run Quantum Chemistry Calculations**: Perform single-point energy, geometry optimization (with optional frozen-atom constraints), harmonic frequency, thermochemistry, and excited-state (TD-DFT / TDA) calculations using built-in **xtb**, **Psi4**, and **PySCF** engines.
- **Visualize Orbitals, Spectra & Vibrations**: Inspect 3D HOMO, LUMO, and electron-density surfaces, animate vibrational normal modes, and view interactive MO energy diagrams, IR spectra, UV-Vis spectra, and optimization convergence plots.
- **Save & Share Reproducible Projects**: Organize molecules and calculation records in a project database, compare energies across runs, export publication-ready PNG/CSV plots, and package projects into verified `.rho.zip` archives.

## Quick 4-Step Workflow

1. **Create or Load a Molecule**: Use **File → Load Sample**, **Build from SMILES / InChI** (`Ctrl+Shift+S`), or click elements in the **Molecular Sketcher** panel.
2. **Configure a Calculation**: Press `Ctrl+Return` (**Calculate → New Calculation...**), select an engine (**xtb**, **Psi4**, or **PySCF**), choose the calculation type and method, and click **Run Calculation**.
3. **Explore Results**: Switch to the **Calculation Results** panel to inspect energies, molecular orbitals, 3D orbital surfaces, vibrational animations, and spectra.
4. **Save Your Work**: Open or create a project (**File → New Project...** / **Save Molecule to Project**) to keep every molecule and calculation record organized.
