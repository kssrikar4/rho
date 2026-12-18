#!/usr/bin/env python3
"""Self-contained molecular format & informatics bridge using RDKit and Open Babel."""

import json
import sys
from typing import Any, Dict, List


def rdkit_from_identifier(identifier: str, optimize: bool = True) -> Dict[str, Any]:
    from rdkit import Chem
    from rdkit.Chem import AllChem

    ident = identifier.strip()
    if ident.startswith("InChI="):
        mol = Chem.MolFromInchi(ident)
        if mol is None:
            return {"ok": False, "error": f"Invalid InChI: {ident}"}
    else:
        mol = Chem.MolFromSmiles(ident)
        if mol is None:
            return {"ok": False, "error": f"Invalid SMILES: {ident}"}

    mol = Chem.AddHs(mol)
    params = AllChem.ETKDGv3()
    params.randomSeed = 42
    cid = AllChem.EmbedMolecule(mol, params)
    if cid < 0:
        cid = AllChem.EmbedMolecule(mol, AllChem.ETKDG())
    if cid < 0:
        return {"ok": False, "error": "3D embedding failed for identifier"}

    if optimize:
        if AllChem.MMFFHasAllMoleculeParams(mol):
            AllChem.MMFFOptimizeMolecule(mol, maxIters=500)
        else:
            AllChem.UFFOptimizeMolecule(mol, maxIters=500)

    return _rdkit_mol_to_dict(mol, name=ident)


def rdkit_to_identifiers(atoms: List[Dict[str, Any]], bonds: List[Dict[str, Any]]) -> Dict[str, Any]:
    from rdkit import Chem

    mol = _dict_to_rdkit_mol(atoms, bonds)
    return {
        "ok": True,
        "smiles": Chem.MolToSmiles(mol),
        "inchi": Chem.MolToInchi(mol),
    }


def _dict_to_rdkit_mol(atoms: List[Dict[str, Any]], bonds: List[Dict[str, Any]]):
    from rdkit import Chem

    rw = Chem.RWMol()
    id_to_idx = {}
    for idx, a in enumerate(atoms):
        atom = Chem.Atom(int(a["z"]))
        atom.SetFormalCharge(int(a.get("formal_charge", 0)))
        iso = int(a.get("isotope", 0))
        if iso > 0:
            atom.SetIsotope(iso)
        ridx = rw.AddAtom(atom)
        id_to_idx[a["id"]] = ridx

    order_map = {
        1: Chem.BondType.SINGLE,
        2: Chem.BondType.DOUBLE,
        3: Chem.BondType.TRIPLE,
        4: Chem.BondType.AROMATIC,
    }
    for b in bonds:
        ia = id_to_idx.get(b["a"])
        ib = id_to_idx.get(b["b"])
        if ia is not None and ib is not None:
            rw.AddBond(ia, ib, order_map.get(int(b.get("order", 1)), Chem.BondType.SINGLE))

    mol = rw.GetMol()
    Chem.SanitizeMol(mol, catchErrors=True)
    conf = Chem.Conformer(mol.GetNumAtoms())
    for idx, a in enumerate(atoms):
        conf.SetAtomPosition(idx, (float(a["x"]), float(a["y"]), float(a["z_coord"])))
    mol.AddConformer(conf, assignId=True)
    return mol


def rdkit_clean_geometry(atoms: List[Dict[str, Any]], bonds: List[Dict[str, Any]]) -> Dict[str, Any]:
    from rdkit.Chem import AllChem

    mol = _dict_to_rdkit_mol(atoms, bonds)
    if AllChem.MMFFHasAllMoleculeParams(mol):
        AllChem.MMFFOptimizeMolecule(mol, maxIters=300)
    else:
        AllChem.UFFOptimizeMolecule(mol, maxIters=300)

    return _rdkit_mol_to_dict(mol, name="Cleaned")


def rdkit_generate_conformers(smiles: str, n_confs: int = 10) -> Dict[str, Any]:
    from rdkit import Chem
    from rdkit.Chem import AllChem

    mol = Chem.MolFromSmiles(smiles)
    if mol is None:
        return {"ok": False, "error": f"Invalid SMILES: {smiles}"}
    mol = Chem.AddHs(mol)
    params = AllChem.ETKDGv3()
    params.randomSeed = 42
    params.numThreads = 0  # use all available C++ threads
    cids = list(AllChem.EmbedMultipleConfs(mol, numConfs=n_confs, params=params))
    if not cids:
        return {"ok": False, "error": "Conformer embedding failed"}

    energies = []
    if AllChem.MMFFHasAllMoleculeParams(mol):
        res = AllChem.MMFFOptimizeMoleculeConfs(mol, numThreads=0, maxIters=300)
        energies = [float(e) for _, e in res]
    else:
        res = AllChem.UFFOptimizeMoleculeConfs(mol, numThreads=0, maxIters=300)
        energies = [float(e) for _, e in res]

    frames = []
    for i, cid in enumerate(cids):
        d = _rdkit_mol_to_dict(mol, name=f"Conf_{i+1}", conf_id=cid)
        d["energy_kcal_mol"] = energies[i] if i < len(energies) else None
        frames.append(d)
    frames.sort(key=lambda x: x.get("energy_kcal_mol") or 0.0)
    return {"ok": True, "conformers": frames}


def openbabel_export_json(atoms: List[Dict[str, Any]], bonds: List[Dict[str, Any]],
                          name: str, charge: int, out_format: str) -> Dict[str, Any]:
    from openbabel import openbabel as ob

    conv = ob.OBConversion()
    if not conv.SetOutFormat(out_format):
        return {"ok": False, "error": f"Unsupported output format: {out_format}"}

    mol = ob.OBMol()
    mol.SetTitle(name)
    mol.BeginModify()
    id_to_ob_idx = {}
    for a in atoms:
        ob_atom = mol.NewAtom()
        ob_atom.SetAtomicNum(int(a["z"]))
        ob_atom.SetVector(float(a["x"]), float(a["y"]), float(a["z_coord"]))
        ob_atom.SetFormalCharge(int(a.get("formal_charge", 0)))
        iso = int(a.get("isotope", 0))
        if iso > 0:
            ob_atom.SetIsotope(iso)
        id_to_ob_idx[a["id"]] = ob_atom.GetIdx()

    for b in bonds:
        ia = id_to_ob_idx.get(b["a"])
        ib = id_to_ob_idx.get(b["b"])
        if ia is not None and ib is not None:
            order = int(b.get("order", 1))
            mol.AddBond(ia, ib, 1 if order == 4 else order)
            if order == 4:
                ob_bond = mol.GetBond(ia, ib)
                if ob_bond is not None:
                    ob_bond.SetAromatic()
    mol.SetTotalCharge(int(charge))
    mol.EndModify()
    return {"ok": True, "output": conv.WriteString(mol)}


def openbabel_read_to_json(input_path: str, input_fmt: str) -> Dict[str, Any]:
    from openbabel import openbabel as ob

    conv = ob.OBConversion()
    if not conv.SetInFormat(input_fmt):
        return {"ok": False, "error": f"Unsupported input format: {input_fmt}"}
    mol = ob.OBMol()
    if not conv.ReadFile(mol, input_path):
        return {"ok": False, "error": f"Failed to read {input_path} as {input_fmt}"}

    atoms = []
    for atom in ob.OBMolAtomIter(mol):
        atoms.append({
            "id": atom.GetIdx(),
            "z": atom.GetAtomicNum(),
            "x": atom.GetX(),
            "y": atom.GetY(),
            "z_coord": atom.GetZ(),
            "formal_charge": atom.GetFormalCharge(),
            "isotope": atom.GetIsotope(),
        })
    bonds = []
    for idx, bond in enumerate(ob.OBMolBondIter(mol), start=1):
        order = 4 if bond.IsAromatic() else bond.GetBondOrder()
        bonds.append({
            "id": idx,
            "a": bond.GetBeginAtomIdx(),
            "b": bond.GetEndAtomIdx(),
            "order": max(1, min(4, int(order))),
        })
    return {
        "ok": True,
        "name": mol.GetTitle() or "Imported",
        "charge": mol.GetTotalCharge(),
        "multiplicity": mol.GetTotalSpinMultiplicity(),
        "atoms": atoms,
        "bonds": bonds,
    }


def _rdkit_mol_to_dict(mol, name: str, conf_id: int = 0) -> Dict[str, Any]:
    from rdkit import Chem

    conf = mol.GetConformer(conf_id)
    atoms = []
    for i, atom in enumerate(mol.GetAtoms()):
        pos = conf.GetAtomPosition(i)
        atoms.append({
            "id": i + 1,
            "z": atom.GetAtomicNum(),
            "x": float(pos.x),
            "y": float(pos.y),
            "z_coord": float(pos.z),
            "formal_charge": atom.GetFormalCharge(),
            "isotope": atom.GetIsotope(),
        })
    bonds = []
    for idx, bond in enumerate(mol.GetBonds(), start=1):
        bt = bond.GetBondType()
        order = 1
        if bt == Chem.BondType.DOUBLE:
            order = 2
        elif bt == Chem.BondType.TRIPLE:
            order = 3
        elif bt == Chem.BondType.AROMATIC or bond.GetIsAromatic():
            order = 4
        bonds.append({
            "id": idx,
            "a": bond.GetBeginAtomIdx() + 1,
            "b": bond.GetEndAtomIdx() + 1,
            "order": order,
        })
    return {
        "ok": True,
        "name": name,
        "charge": Chem.GetFormalCharge(mol),
        "multiplicity": 1,
        "atoms": atoms,
        "bonds": bonds,
    }


def archive_export(db_path: str, zip_path: str, project_name: str) -> Dict[str, Any]:
    import hashlib
    import os
    import zipfile
    from datetime import datetime, timezone

    if not os.path.isfile(db_path):
        return {"ok": False, "error": f"Database not found: {db_path}"}

    h = hashlib.sha256()
    with open(db_path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)

    manifest = {
        "format": "rho-project-archive",
        "format_version": 1,
        "project_name": project_name,
        "db_filename": "project.rho.sqlite",
        "db_sha256": h.hexdigest(),
        "created_utc": datetime.now(timezone.utc).isoformat(),
    }

    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("manifest.json", json.dumps(manifest, indent=2))
        zf.write(db_path, arcname="project.rho.sqlite")

    return {"ok": True, "zip_path": zip_path, "sha256": manifest["db_sha256"]}


def archive_import(zip_path: str, dest_db_path: str) -> Dict[str, Any]:
    import hashlib
    import zipfile

    if not zipfile.is_zipfile(zip_path):
        return {"ok": False, "error": f"Not a valid ZIP archive: {zip_path}"}

    with zipfile.ZipFile(zip_path, "r") as zf:
        names = zf.namelist()
        if "manifest.json" not in names or "project.rho.sqlite" not in names:
            return {"ok": False, "error": "Archive missing manifest.json or project.rho.sqlite"}

        manifest = json.loads(zf.read("manifest.json").decode("utf-8"))
        if manifest.get("format") != "rho-project-archive":
            return {"ok": False, "error": "Unrecognized archive format"}

        db_bytes = zf.read("project.rho.sqlite")
        actual_sha = hashlib.sha256(db_bytes).hexdigest()
        expected_sha = manifest.get("db_sha256", "")
        if expected_sha and actual_sha != expected_sha:
            return {"ok": False, "error": "Archive integrity check failed (SHA-256 mismatch)"}

        with open(dest_db_path, "wb") as out:
            out.write(db_bytes)

    return {"ok": True, "project_name": manifest.get("project_name", "Imported"), "db_path": dest_db_path}


def main() -> int:
    try:
        req = json.load(sys.stdin)
        op = req.get("op")
        if op in ("from_smiles", "from_identifier"):
            res = rdkit_from_identifier(req.get("identifier", req.get("smiles", "")), req.get("optimize", True))
        elif op == "to_identifiers":
            res = rdkit_to_identifiers(req["atoms"], req["bonds"])
        elif op == "clean":
            res = rdkit_clean_geometry(req["atoms"], req["bonds"])
        elif op == "conformers":
            res = rdkit_generate_conformers(req["smiles"], int(req.get("n_confs", 10)))
        elif op == "ob_read":
            res = openbabel_read_to_json(req["path"], req["format"])
        elif op == "ob_export":
            res = openbabel_export_json(
                req["atoms"], req["bonds"], req.get("name", "Exported"),
                int(req.get("charge", 0)), req["out_format"])
        elif op == "archive_export":
            res = archive_export(req["db_path"], req["zip_path"], req.get("project_name", "rho"))
        elif op == "archive_import":
            res = archive_import(req["zip_path"], req["dest_db_path"])
        else:
            res = {"ok": False, "error": f"Unknown operation: {op}"}
    except Exception as exc:
        res = {"ok": False, "error": str(exc)}

    json.dump(res, sys.stdout)
    return 0 if res.get("ok") else 1


if __name__ == "__main__":
    sys.exit(main())
