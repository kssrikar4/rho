# Welcome to rho (ρ)

**rho (ρ)** is a desktop computational chemistry workspace for constructing three-dimensional molecular structures, executing quantum-chemical calculations, and analyzing electronic, vibrational, optical, non-covalent, and dynamical properties in a single environment.

## Capabilities

- **Molecular Construction & Preparation**: Build atoms and bonds interactively in 3D, insert templates (`Water`, `Methane`, `Benzene`), import standard formats (`XYZ`, `MOL`, `SDF`, `PDB`, `CIF`, `MOL2`), generate 3D conformers from `SMILES` or `InChI`, and open multiple independent windows (`Ctrl+Shift+N`).
- **Quantum Chemistry & Dynamics**: Run single-point energy, geometry optimization (with optional frozen-atom constraints), analytical gradient, harmonic frequency and thermochemistry, excited-state (`TD-DFT` / `TDA`), implicit solvation (`ALPB`, `CPCM`, `SMD`), and molecular dynamics (`GFN2-xTB` and optional `CP2K` DFT AIMD) calculations using bundled **xtb**, **Psi4**, **PySCF**, and optional **CP2K** engines.
- **Electronic, Spectroscopic & Interaction Analysis**: Inspect 3D `HOMO`, `LUMO`, total electron-density, and 3-color **NCI (RDG)** isosurfaces; animate vibrational normal modes; and view labeled **MO Energy Level**, **Total Density of States (TDOS)**, **IR**, **UV-Vis**, **NCI scatter**, **Optimization History**, and **Kabsch-aligned MD RMSD** plots.
- **Projects, Comparison & Reproducibility**: Store molecules and calculation records in self-contained SQLite project files (`.rho.sqlite`), rank complex stability and compute interaction energies (`ΔE` in kcal/mol), export PNG/CSV plots and Markdown reports, and package projects into SHA-256 verified `.rho.zip` archives.

## Standard Four-Step Workflow

1. **Prepare a Structure**: Use **File → Load Sample**, **Build from SMILES / InChI** (`Ctrl+Shift+S`), or build interactively with the **Molecular Sketcher**.
2. **Configure & Run**: Press `Ctrl+Return` (**Calculate → New Calculation...**), select the calculation type (and **Dynamics Tier** for MD), review parameters, and click **Run Calculation**. Stop any active job with `Ctrl+.` or the status bar **Stop Calculation** button.
3. **Analyze Results**: Inspect energies, thermochemistry, orbitals, DOS, 3D surfaces, vibrational animations, NCI scatter plots, UV-Vis spectra, and MD RMSD trajectories in **Calculation Results**.
4. **Archive & Share**: Save structures and runs to a project (**File → New Project...** / **Save Molecule to Project**, `Ctrl+S`), compare runs in **Calculation History (`Ctrl+H`)**, or export a `.rho.zip` archive.
