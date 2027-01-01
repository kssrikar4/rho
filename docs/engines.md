# Running Calculations

Press **`Ctrl+Return`** (or open **Calculate → New Calculation...**) to configure and launch a computational chemistry job.

In standard mode, **rho** automatically selects the computational engine best suited to the requested task (using `B3LYP/def2-SVP` defaults for DFT jobs). Enable **Expert Configuration Mode** to choose an engine manually and expose advanced convergence, basis-set, GPU, and resource settings.

## Automatic Task-to-Engine Assignment

| Calculation Type | Default Engine | Rationale |
|---|---|---|
| **Single-Point Energy** | **PySCF** | Electronic energies, orbital eigenvalues, SMD solvation, and volumetric `HOMO`, `LUMO`, electron-density, and NCI (RDG) cube files |
| **Geometry Optimization** | **Psi4** | Analytical DFT gradients, CPCM solvation, D3(BJ) dispersion, and frozen-atom constraints |
| **Frequency & Thermochemistry** | **xtb** | Rapid GFN2-xTB harmonic Hessian, IR intensities, normal mode vectors, and thermochemical corrections |
| **Analytical Gradient** | **Psi4** | Ab initio and DFT nuclear gradients |
| **Excited States / UV-Vis** | **PySCF** | Singlet and triplet `TD-DFT` / `TDA` excitation energies and oscillator strengths |
| **Molecular Dynamics** | **Adaptive** (`xtb` or `CP2K`) | Selected via the **Dynamics Tier** control (see below) |

## Adaptive Molecular Dynamics (`Dynamics Tier`)

In standard mode, selecting **Molecular Dynamics** displays a **Dynamics Tier** selector with a live status readout showing which engine was chosen and why:

- **`Auto (Recommended)`**:
  - Selects **CP2K DFT AIMD** for transition-metal, lanthanide, actinide, or open-shell (`multiplicity > 1`) complexes with `≤ 100` atoms and trajectories `< 2.0 ps` (when CP2K is installed).
  - Selects **GFN2-xTB** for closed-shell organic and main-group systems, large structures (`> 100` atoms), or long trajectories (`≥ 2.0 ps`), providing genuine semi-empirical quantum mechanics at roughly two orders of magnitude higher speed than full DFT AIMD.
- **`Fast QM (GFN2-xTB)`**: Forces GFN2-xTB molecular dynamics regardless of system composition.
- **`Full DFT AIMD (CP2K)`**: Requests CP2K DFT ab initio molecular dynamics (`PBE/DZVP-MOLOPT-SR-GTH` with GTH pseudopotentials and NVT CSVR thermostat). Falls back to `GFN2-xTB` if CP2K is not installed.

For small MD systems (`≤ 10` atoms) in standard mode, **rho** caps CPU threads to `4` to reduce OpenMP synchronization overhead. For **xtb** trajectories of `≤ 1.0 ps`, coordinates are written every `2.0 fs` (rather than `10.0 fs`) to better resolve fast bond vibrations such as O–H stretches (~`9.3 fs` period).

## Supported Methods, Basis Sets & Solvation

- **xtb**: `GFN2-xTB`, `GFN1-xTB`, and `GFN0-xTB`, with optional **ALPB** implicit solvation.
- **Psi4 & PySCF**: `HF`, `PBE`, `B3LYP`, `PBE0`, `M06-2X`, `ωB97X-D`, `MP2`, `CCSD`, and `CCSD(T)` (Psi4), across basis sets from `STO-3G` and `def2-SVP` up to `def2-QZVP`, `cc-pVTZ`, `aug-cc-pVDZ`, `ma-def2-SVP`, and `LANL2DZ`.
- **Implicit Solvation**: **ALPB** (`xtb`), **CPCM** (`Psi4`), and **SMD** (`PySCF` / `Psi4`).
- **Dispersion**: **D3(BJ)** dispersion correction (`Psi4`).
- **CP2K**: `PBE`, `BLYP`, and `LDA` functionals with `DZVP-MOLOPT-SR-GTH` basis sets and GTH pseudopotentials (optional CUDA offload build).

## GPU Acceleration

- **Linux GPU release (`rho-2027.0.0-linux-x86_64-gpu.tar.gz`)** bundles `cupy-cuda12x` and `gpu4pyscf-cuda12x` for CUDA-accelerated **PySCF** calculations on compatible NVIDIA GPUs.
- **CP2K** supports CUDA offload when built with `offload_cuda`.
- In **Expert Configuration Mode**, a **GPU Acceleration** selector is shown for **PySCF** and **CP2K** jobs.

## Frozen-Atom Constraints & Cancellation

- Check **Frz** next to any atom in the **Molecular Inspector** before running a **Geometry Optimization** with **xtb** or **Psi4** to hold those atoms fixed while the remaining coordinates relax.
- Stop any running calculation or MD simulation at any time with **`Ctrl+.`**, **Calculate → Stop / Cancel Calculation**, or the status bar **Stop Calculation (Ctrl+.)** button.

## Expert Configuration Mode

Enable **Expert Configuration Mode** in Calculation Setup to:

- Override the automatically assigned engine.
- Configure **SCF Convergence**, **Max SCF Iterations**, **DIIS**, **SCF Damping**, **Initial Guess** (`Auto`, `SAD`, `Core`), **DFT Integration Grid** (`Coarse` to `Ultrafine`), **Density Fitting / RI**, **CPU Threads**, and **Memory**.
- Toggle **TD-DFT (Full RPA)** versus **TDA / CIS** and singlet/triplet multiplicity for excited-state calculations.
- Configure **MD Time (ps)**, **Time Step (fs)**, and **Temperature (K)**.
- Select **GPU Acceleration** backend (`PySCF` / `CP2K`) and directly inspect or edit the generated input script before clicking **Run Calculation**.
