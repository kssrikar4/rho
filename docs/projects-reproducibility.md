# Projects, Batch Jobs & Archives

## Managing Projects

- **File → New Project...** / **Open Project...**: Store molecules and every calculation record together in a single `.rho.sqlite` project file.
- **Save Molecule to Project (`Ctrl+S`)**: Saves the active 3D structure into the **Project Explorer**; double-click any saved molecule to reload it.

## Calculation History & Comparison

Open **Calculate → Calculation History & Compare...** (`Ctrl+H`) to:

- Search and filter past runs by engine, method, basis set, or status.
- Inspect the exact input script and output log for any historical calculation.
- Select two or more calculations and click **Compare Selected** to view relative energies (ΔE in kcal/mol).

## Portable Project Archives (`.rho.zip`)

- **File → Export Project Archive (.rho.zip)...**: Bundles your project database with a SHA-256 integrity manifest into a single portable ZIP file for sharing or backup.
- **File → Import Project Archive (.rho.zip)...**: Verifies the archive's SHA-256 checksum before opening the project.

## Parallel Conformer Screening & HPC

- **Calculate → Conformer Search + Parallel Batch xtb...**: Enter a SMILES string to generate a 3D conformer ensemble and evaluate all conformers in parallel across your CPU cores using `GFN2-xTB`.
- **Slurm Scripts**: In **Calculation Setup**, click **Export Slurm Script...** to save a ready-to-submit cluster job script (`#SBATCH`) for HPC systems.
