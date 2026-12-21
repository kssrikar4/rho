# Running Calculations

Press **`Ctrl+Return`** (or open **Calculate → New Calculation...**) to configure and launch a quantum chemistry job.

In standard mode, **rho** automatically selects the computational engine best suited to the requested calculation type (with `B3LYP/def2-SVP` defaults for DFT tasks). Enable **Expert Configuration Mode** to override the assigned engine manually.

## Automatic Task-to-Engine Assignment

| Calculation Type | Assigned Engine | Rationale |
|---|---|---|
| **Single-Point Energy** | **PySCF** | Electronic energies, orbital eigenvalues, and volumetric 3D HOMO/LUMO and density cubes |
| **Geometry Optimization** | **Psi4** | Analytical DFT gradients, CPCM solvation, D3(BJ) dispersion, and frozen-atom constraints |
| **Frequency & Thermochemistry** | **xtb** | Rapid GFN2-xTB harmonic Hessian, IR intensities, normal mode vectors, and thermochemical corrections |
| **Analytical Gradient** | **Psi4** | Ab initio and DFT nuclear gradients |
| **Excited States / UV-Vis** | **PySCF** | Singlet and triplet TD-DFT / TDA excitation energies and oscillator strengths |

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
