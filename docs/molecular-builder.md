# Building & Editing Molecules

## Using the Molecular Sketcher

The **Molecular Sketcher** dock on the left lets you construct molecules interactively:

- **Orbit (`F1`)**: Left-drag to rotate the camera, Right-drag (or `Shift + Left-drag`) to pan, scroll wheel to zoom, and click an atom to select it.
- **Box Sel (`Alt + Left-drag`)**: Drag a rectangle over any region of the 3D viewport to select multiple atoms at once. Hold `Ctrl` or `Shift` while dragging to add to your selection.
- **+ Atom (`F2`)**: Click an element button (`C`, `H`, `N`, `O`, `F`, `P`, `S`, `Cl`, `Br`, or **Table...** for all 118 elements), then click in empty space to place an atom or click an existing atom to attach a bonded neighbor.
- **Bond (`F3`)**: Choose a bond order (**1**, **2**, **3**, or **Ar** for aromatic) and click two atoms to connect them or cycle the bond order.
- **Erase (`F4`)**: Click any atom to remove it and its attached bonds.
- **Measure (`F5`)**: Click 2 atoms for bond distance (Å), 3 atoms for bond angle (°), or 4 atoms for dihedral angle (°).
- **Templates & Cleanup**: Load **Water**, **Methane**, or **Benzene**, click **SMILES / InChI...** (`Ctrl+Shift+S`) to generate a 3D structure from a chemical identifier, or click **Clean 3D (MMFF94)** to relax strained geometries.

## Selection Menu

The **Select** menu provides quick ways to target groups of atoms:

- **Select All (`Ctrl+A`)**, **Clear Selection (`Esc`)**, and **Invert Selection (`Ctrl+Shift+I`)**.
- **Connected Fragment (`Ctrl+F`)**: Expands your selection to the entire bonded molecule or fragment.
- **By Element...**: Selects every atom of a chosen element.

## Molecular Inspector & Internal Coordinates

Use the **Molecular Inspector** on the right to:

- Edit the molecule **Name**, total **Charge**, and **Spin Multiplicity** (rho automatically checks whether your spin state is consistent with the total electron count).
- Edit individual atom **X, Y, Z** coordinates (in Å), **Isotope** mass numbers (`0` = standard atomic weight), **Fragment** numbers, and **Frozen (`Frz`)** constraints.
- **Edit Bond Lengths, Angles & Dihedrals (`Ctrl+G`)**: Select 2, 3, or 4 atoms in the 3D viewport, then choose **Edit → Edit Internal Coordinate...** to set an exact distance, angle, or dihedral. Connected groups move together automatically without breaking bonds.

## Clipboard & File Formats

- **Copy / Paste (`Ctrl+C` / `Ctrl+V`)**: Copy selected atoms (or the whole molecule) and paste them with all bond orders, charges, and isotopes intact.
- **Import / Export (`Ctrl+I` / `Ctrl+E`)**: Open and save `.xyz`, `.mol`, `.sdf`, `.pdb`, `.cif`, and `.mol2` files.
- **Multiple Molecules**: Use **File → New Window** (`Ctrl+Shift+N`) to open additional independent **rho** windows side by side.
- **Chemical Identifiers**: Use **File → Show SMILES & InChI...** to view the SMILES and InChI strings for the current molecule.
