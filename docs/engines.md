# Running Calculations

Press **`Ctrl+Return`** (or open **Calculate → New Calculation...**) to configure and launch a quantum chemistry job.

The setup window automatically adapts to your chosen engine—only options supported by that engine and calculation type are shown.

## Available Engines

| Engine | Best For | Supported Calculations |
|---|---|---|
| **xtb** | Fast geometry optimizations, conformational screening, and frequencies for large organic/inorganic systems | Single-Point Energy, Geometry Optimization, Frequency & Thermochemistry, Analytical Gradient |
| **Psi4** | Accurate ab initio & DFT energies, geometries, vibrational spectra, and coupled-cluster benchmarks | Single-Point Energy, Geometry Optimization, Frequency & Thermochemistry, Analytical Gradient |
| **PySCF** | DFT/HF calculations, 3D orbital/density cubes, and UV-Vis excited-state spectra | Single-Point Energy, Geometry Optimization, Analytical Gradient, Excited States (TD-DFT / TDA) |

## Methods & Solvation

- **xtb**: `GFN2-xTB`, `GFN1-xTB`, `GFN0-xTB`, with optional **ALPB** implicit solvation.
- **Psi4 & PySCF**: `HF`, `PBE`, `B3LYP`, `PBE0`, `M06-2X`, `ωB97X-D`, `MP2`, `CCSD`, and `CCSD(T)` (Psi4), across basis sets from `STO-3G` and `def2-SVP` up to `def2-QZVP`, `cc-pVTZ`, `aug-cc-pVDZ`, `ma-def2-SVP`, and `LANL2DZ`. Psi4 also supports **D3(BJ)** dispersion and **CPCM** solvation.

## Frozen-Atom Constraints

Check **Frz** next to any atom in the **Molecular Inspector** before running a **Geometry Optimization** with **xtb** or **Psi4** to hold those atoms fixed while the rest of the molecule relaxes.

## Expert Configuration Mode

Check **Expert Configuration Mode** in Calculation Setup to:

- Adjust **SCF Convergence**, **Max SCF Iterations**, **DIIS**, **SCF Damping**, **Initial Guess** (`Auto`, `SAD`, `Core`), **DFT Integration Grid** (`Coarse` to `Ultrafine`), **Density Fitting / RI**, **CPU Threads**, and **Memory**.
- Toggle **TD-DFT (Full RPA)** vs. **TDA / CIS** and singlet/triplet states for excited-state runs.
- Inspect or directly edit the generated engine input before clicking **Run Calculation**.
