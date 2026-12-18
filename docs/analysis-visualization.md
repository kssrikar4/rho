# Analyzing Results & Plots

When a calculation finishes, the **Calculation Results** dock opens automatically with organized tabs for every computed property.

## Summary & Thermochemistry

Displays calculation status, engine version, elapsed time, total electronic energy in **Hartree (Eₕ)**, **eV**, and **kcal/mol**, point-group symmetry, HOMO–LUMO gap (eV), dipole moment (Debye), and thermochemical properties (**ZPE**, **Enthalpy H**, **Entropy S** in cal/(mol·K), and **Gibbs Free Energy G**).

## Molecular Orbitals & 3D Surfaces

- **MO Table & Energy Diagram**: Lists orbital energies (Eₕ and eV) alongside an interactive **Molecular Orbital Energy Level Diagram** highlighting the **HOMO** (green) and **LUMO** (orange).
- **3D Orbital & Electron Density Surfaces**: For **PySCF** calculations, use the **3D Surface** dropdown at the top of the **Orbitals** tab to display **HOMO**, **LUMO**, or **Electron Density** directly in the 3D viewport. Adjust the **Isovalue** (default `0.020` a.u.) to expand or tighten the positive (blue) and negative (red) lobes.

## Vibrations, IR Spectrum & Mode Animation

- Available after running **Frequency & Thermochemistry** with **xtb** or **Psi4**.
- Lists harmonic frequencies (cm⁻¹) and IR intensities (km/mol), flagging any **imaginary frequencies** (`< 0 cm⁻¹`) in red.
- **Scale**: Enter a frequency scaling factor (for example, `0.961`) to update all frequencies and the broadened IR spectrum immediately.
- **Animate Mode**: Select any vibrational mode and click **Animate Mode** (with adjustable **Amp** amplitude) to watch the atoms vibrate in 3D without altering your molecule's coordinates.

## Optimization History & UV-Vis Spectra

- **Opt History**: Plots relative energy (ΔE in kcal/mol) across optimization steps for **xtb** and **Psi4** geometry optimizations.
- **Excited States**: Lists **PySCF** TD-DFT/TDA excitation energies (eV), wavelengths (nm), and oscillator strengths (`f`), plotted as an auto-ranged UV-Vis absorption spectrum.

## Downloading Plots & Reports

- Click **Save Plot...** (or right-click any plot) to save a high-resolution **PNG** image or export the underlying **CSV** data.
- Click **Export Report...** to save a formatted Markdown summary of the calculation.
