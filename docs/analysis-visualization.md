# Analyzing Results & Plots

When a calculation completes, the **Calculation Results** panel displays parsed outputs across organized tabs. All axis-based plots (**IR**, **UV-Vis**, **NCI**, and **MD / RMSD**) render labeled horizontal and vertical axes with gridlines and scale-aware tick values.

## Summary & Thermochemistry

Reports calculation status, engine and version, execution device (`CPU` or `CUDA`), elapsed wall time, total electronic energy in **Hartree (Eₕ)**, **eV**, and **kcal/mol**, point-group symmetry, HOMO–LUMO gap (eV), dipole moment (Debye), and thermochemical properties (**ZPE**, **Enthalpy H**, **Entropy S** in cal/(mol·K), and **Gibbs Free Energy G**).

## Orbitals, Total DOS & 3D Surfaces

- **MO Table & Energy Diagram**: Lists molecular orbital eigenvalues (Eₕ and eV) alongside an interactive **MO Energy Levels** diagram highlighting the **HOMO** (green) and **LUMO** (orange).
- **Total Density of States (TDOS)**: Switch the plot mode selector in the **Orbitals** tab from **MO Energy Levels** to **Total DOS (TDOS)** to view the broadened density of states (`DOS (states/eV)` vs. `Energy (eV)`).
- **3D Volumetric Isosurfaces**: For **PySCF** calculations, use the **3D Surface** dropdown to render:
  - **HOMO** and **LUMO** orbital lobes (positive blue, negative red).
  - **Electron Density** isosurface.
  - **NCI (RDG)** non-covalent interaction isosurface with 3-color `sign(λ₂)ρ` mapping (**blue** = attractive/hydrogen bonding, **green** = weak van der Waals interactions, **red** = steric repulsion).
  - Adjust **Isovalue** (default `0.020` a.u.) to expand or tighten the rendered surface.

## Non-Covalent Interaction (NCI / RDG) Plot

The **NCI (RDG)** tab displays the reduced density gradient (`RDG`) scatter plot versus `sign(λ₂)ρ` (a.u.) across `[-0.06, +0.06]` a.u., color-coded consistently with the 3D NCI isosurface.

## Vibrations, IR Spectrum & Mode Animation

- Available after **Frequency & Thermochemistry** calculations with **xtb** or **Psi4**.
- Lists harmonic frequencies (cm⁻¹) and IR intensities (km/mol), highlighting any **imaginary frequencies** (`< 0 cm⁻¹`) in red.
- **Scale**: Apply a vibrational scaling factor (e.g., `0.961`) to update frequencies and the broadened IR spectrum immediately.
- **Animate Mode**: Select a vibrational mode and click **Animate Mode** (with adjustable **Amp** amplitude) to visualize nuclear displacements in 3D without altering stored coordinates.

## Optimization History & Excited States (UV-Vis)

- **Opt History**: Plots relative energy (`ΔE` in kcal/mol) across geometry optimization cycles.
- **Excited States**: Tabulates **PySCF** `TD-DFT` / `TDA` excitation energies (eV), wavelengths (nm), and oscillator strengths (`f`), alongside a broadened UV-Vis absorption spectrum.

## Molecular Dynamics (MD / RMSD)

- Plots root-mean-square deviation (**RMSD (Å)**) against simulation **Time (fs)** as a **continuous line trajectory** with data point markers (no vertical sticks or spectral broadening).
- RMSD is computed after optimal **Kabsch quaternion rotational and translational alignment** against the initial trajectory frame, ensuring rigid-body drift contributes `0.000 Å`.
- Timestamps are derived from the actual trajectory dump interval (`xtb`) or simulation `TIMESTEP` (`CP2K`).
- *Physical note*: Born–Oppenheimer QM MD propagates classical nuclei on a quantum potential energy surface (nuclear quantum effects require path-integral methods such as PIMD/RPMD). Short trajectories (e.g., `0.20 ps`) serve as local conformational/vibrational previews rather than full liquid-phase equilibration.

## Exporting Plots & Reports

- Click **Save Plot...** (or right-click any plot) to export a high-resolution **PNG** image or raw **CSV** data table.
- Click **Export Report...** to save a formatted Markdown summary of the calculation.
