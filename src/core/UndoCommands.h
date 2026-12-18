#pragma once

#include "core/Molecule.h"

#include <QUndoCommand>
#include <functional>
#include <vector>

namespace rho {

using MoleculeChangedCallback = std::function<void()>;

class AddAtomCommand : public QUndoCommand {
public:
    AddAtomCommand(Molecule* mol, int atomicNumber, const Vec3& pos,
                   MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;
    AtomId addedAtomId() const { return m_atom.id; }

private:
    Molecule* m_mol;
    Atom m_atom;
    bool m_initialized = false;
    MoleculeChangedCallback m_onChanged;
};

class RemoveAtomCommand : public QUndoCommand {
public:
    RemoveAtomCommand(Molecule* mol, AtomId atomId,
                      MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;

private:
    Molecule* m_mol;
    AtomId m_atomId;
    Atom m_savedAtom;
    std::vector<Bond> m_savedBonds;
    bool m_valid = false;
    MoleculeChangedCallback m_onChanged;
};

class MoveAtomCommand : public QUndoCommand {
public:
    MoveAtomCommand(Molecule* mol, AtomId atomId, const Vec3& oldPos, const Vec3& newPos,
                    MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;

private:
    Molecule* m_mol;
    AtomId m_atomId;
    Vec3 m_oldPos;
    Vec3 m_newPos;
    MoleculeChangedCallback m_onChanged;
};

class SetAtomElementCommand : public QUndoCommand {
public:
    SetAtomElementCommand(Molecule* mol, AtomId atomId, int newAtomicNumber,
                          MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;

private:
    Molecule* m_mol;
    AtomId m_atomId;
    int m_oldZ = 0;
    int m_newZ = 0;
    MoleculeChangedCallback m_onChanged;
};

class AddBondCommand : public QUndoCommand {
public:
    AddBondCommand(Molecule* mol, AtomId a, AtomId b, int order,
                   MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;

private:
    Molecule* m_mol;
    AtomId m_a;
    AtomId m_b;
    int m_order;
    Bond m_bond;
    bool m_initialized = false;
    MoleculeChangedCallback m_onChanged;
};

class RemoveBondCommand : public QUndoCommand {
public:
    RemoveBondCommand(Molecule* mol, BondId bondId,
                      MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;

private:
    Molecule* m_mol;
    BondId m_bondId;
    Bond m_savedBond;
    bool m_valid = false;
    MoleculeChangedCallback m_onChanged;
};

class SetBondOrderCommand : public QUndoCommand {
public:
    SetBondOrderCommand(Molecule* mol, BondId bondId, int newOrder,
                        MoleculeChangedCallback onChanged = {});
    void undo() override;
    void redo() override;

private:
    Molecule* m_mol;
    BondId m_bondId;
    int m_oldOrder = 1;
    int m_newOrder = 1;
    MoleculeChangedCallback m_onChanged;
};

} // namespace rho
