# Projects, Batch Jobs & Archives

## Managing Projects

- **File → New Project...** / **Open Project...**: Store molecules and calculation records together in a single SQLite project file. File dialogs filter for **`rho Project (*.sqlite *.rho *.db)`** by default, and creating a new project automatically appends `.rho.sqlite` if no extension is specified.
- **Automatic Reload**: Reopening an existing project automatically loads the last saved molecule into the 3D viewport.
- **Save Molecule to Project (`Ctrl+S`)**: Saves the active 3D structure into the **Project Explorer**; double-click any saved molecule to reload it.
- **Multiple Windows (`File → New Window`, `Ctrl+Shift+N`)**: Open independent **rho** windows to inspect or run calculations on multiple molecules simultaneously.

## Calculation History, Stability Ranking & Interaction Energy

Open **Calculate → Calculation History & Compare...** (`Ctrl+H`) to:

- Search and filter past runs by engine, method, basis set, or status.
- Inspect the original input script and output/error logs for any historical calculation.
- **Stability Ranking**: Select two or more calculations and compare them in the **Comparison** tab, ordered from most stable (lowest energy) to least stable with relative energies (`ΔE` in kcal/mol).
- **Interaction Energy**: Compute complex binding/interaction energy directly from saved runs:
  `E_int = E_complex − (E_ligand + E_metal)`.

## Portable Project Archives (`.rho.zip`)

- **File → Export Project Archive (.rho.zip)...**: Bundles your project database with a SHA-256 integrity manifest into a single portable archive for sharing or archival backup.
- **File → Import Project Archive (.rho.zip)...**: Verifies the SHA-256 checksum before opening the project.

## Parallel Conformer Screening & HPC

- **Calculate → Conformer Search + Parallel Batch xtb...**: Generate a 3D conformer ensemble from a `SMILES` string and evaluate all conformers in parallel across available CPU cores using `GFN2-xTB`.
- **Slurm Scripts**: In **Calculation Setup**, click **Export Slurm Script...** to generate a ready-to-submit `#SBATCH` batch script for HPC clusters.
