# Getting Started & Installation

**rho** ships as a self-contained desktop application. All required scientific engines (**xtb**, **Psi4**, **PySCF**) and chemistry tools are bundled inside the application package—you do not need to install or configure Python separately.

## Installing rho

### Linux (Debian / Ubuntu)

```bash
sudo dpkg -i rho-2026.1.0-linux-x86_64.deb
rho
```

### Linux (Portable Tarball)

```bash
tar -xzf rho-2026.1.0-linux-x86_64.tar.gz
./rho-2026.1.0-linux-x86_64/bin/rho
```

### Windows & macOS

- **Windows**: Run the `rho-2026.1.0-win64.exe` installer from the Releases page and launch **rho** from the Start Menu.
- **macOS**: Open `rho-2026.1.0-macos.dmg`, drag **rho** to **Applications**, and launch it.

## Workspace Overview

The main window is organized into four panels around the central **3D Molecular Viewport**:

- **Left Panel (Molecular Sketcher & Project Explorer)**: One-click tools for building molecules, selecting elements, inserting templates, and browsing saved molecules in your project.
- **Right Panel (Molecular Inspector & Calculation Results)**: View molecular formula, molar mass, charge, spin multiplicity, editable atom coordinates, and all parsed calculation outputs.
- **Bottom Panel (Console & Job Monitor)**: Live status messages, calculation timing, and error notifications.
- **View Menu**: Switch between **Ball & Stick**, **Stick**, and **Space-Fill (vdW)** styles, toggle **Atom Labels**, or switch between **Dark** and **Light** themes.
