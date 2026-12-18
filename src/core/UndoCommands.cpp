#include "core/UndoCommands.h"

namespace rho {

AddAtomCommand::AddAtomCommand(Molecule* mol, int atomicNumber, const Vec3& pos,
                               MoleculeChangedCallback onChanged)
    : QUndoCommand("Add Atom"), m_mol(mol), m_onChanged(std::move(onChanged)) {
    m_atom.atomicNumber = atomicNumber;
    m_atom.position = pos;
}

void AddAtomCommand::redo() {
    if (!m_mol) return;
    if (!m_initialized) {
        m_atom.id = m_mol->addAtom(m_atom.atomicNumber, m_atom.position);
        m_initialized = true;
    } else {
        m_mol->insertAtomWithId(m_atom);
    }
    if (m_onChanged) m_onChanged();
}

void AddAtomCommand::undo() {
    if (!m_mol || !m_initialized) return;
    m_mol->removeAtom(m_atom.id);
    if (m_onChanged) m_onChanged();
}

RemoveAtomCommand::RemoveAtomCommand(Molecule* mol, AtomId atomId,
                                     MoleculeChangedCallback onChanged)
    : QUndoCommand("Remove Atom"), m_mol(mol), m_atomId(atomId), m_onChanged(std::move(onChanged)) {
    if (m_mol) {
        if (const Atom* a = m_mol->findAtom(atomId)) {
            m_savedAtom = *a;
            m_valid = true;
            for (const auto& b : m_mol->bonds()) {
                if (b.atomA == atomId || b.atomB == atomId) {
                    m_savedBonds.push_back(b);
                }
            }
        }
    }
}

void RemoveAtomCommand::redo() {
    if (!m_mol || !m_valid) return;
    m_mol->removeAtom(m_atomId);
    if (m_onChanged) m_onChanged();
}

void RemoveAtomCommand::undo() {
    if (!m_mol || !m_valid) return;
    m_mol->insertAtomWithId(m_savedAtom);
    for (const auto& b : m_savedBonds) {
        m_mol->insertBondWithId(b);
    }
    if (m_onChanged) m_onChanged();
}

MoveAtomCommand::MoveAtomCommand(Molecule* mol, AtomId atomId, const Vec3& oldPos, const Vec3& newPos,
                                 MoleculeChangedCallback onChanged)
    : QUndoCommand("Move Atom"), m_mol(mol), m_atomId(atomId),
      m_oldPos(oldPos), m_newPos(newPos), m_onChanged(std::move(onChanged)) {}

void MoveAtomCommand::redo() {
    if (!m_mol) return;
    m_mol->setAtomPosition(m_atomId, m_newPos);
    if (m_onChanged) m_onChanged();
}

void MoveAtomCommand::undo() {
    if (!m_mol) return;
    m_mol->setAtomPosition(m_atomId, m_oldPos);
    if (m_onChanged) m_onChanged();
}

SetAtomElementCommand::SetAtomElementCommand(Molecule* mol, AtomId atomId, int newAtomicNumber,
                                             MoleculeChangedCallback onChanged)
    : QUndoCommand("Change Element"), m_mol(mol), m_atomId(atomId),
      m_newZ(newAtomicNumber), m_onChanged(std::move(onChanged)) {
    if (m_mol) {
        if (const Atom* a = m_mol->findAtom(atomId)) {
            m_oldZ = a->atomicNumber;
        }
    }
}

void SetAtomElementCommand::redo() {
    if (!m_mol || m_oldZ == 0) return;
    m_mol->setAtomElement(m_atomId, m_newZ);
    if (m_onChanged) m_onChanged();
}

void SetAtomElementCommand::undo() {
    if (!m_mol || m_oldZ == 0) return;
    m_mol->setAtomElement(m_atomId, m_oldZ);
    if (m_onChanged) m_onChanged();
}

AddBondCommand::AddBondCommand(Molecule* mol, AtomId a, AtomId b, int order,
                               MoleculeChangedCallback onChanged)
    : QUndoCommand("Add Bond"), m_mol(mol), m_a(a), m_b(b), m_order(order),
      m_onChanged(std::move(onChanged)) {}

void AddBondCommand::redo() {
    if (!m_mol) return;
    if (!m_initialized) {
        const BondId id = m_mol->addBond(m_a, m_b, m_order);
        if (const Bond* b = m_mol->findBond(id)) {
            m_bond = *b;
            m_initialized = true;
        }
    } else {
        m_mol->insertBondWithId(m_bond);
    }
    if (m_onChanged) m_onChanged();
}

void AddBondCommand::undo() {
    if (!m_mol || !m_initialized) return;
    m_mol->removeBond(m_bond.id);
    if (m_onChanged) m_onChanged();
}

RemoveBondCommand::RemoveBondCommand(Molecule* mol, BondId bondId,
                                     MoleculeChangedCallback onChanged)
    : QUndoCommand("Remove Bond"), m_mol(mol), m_bondId(bondId), m_onChanged(std::move(onChanged)) {
    if (m_mol) {
        if (const Bond* b = m_mol->findBond(bondId)) {
            m_savedBond = *b;
            m_valid = true;
        }
    }
}

void RemoveBondCommand::redo() {
    if (!m_mol || !m_valid) return;
    m_mol->removeBond(m_bondId);
    if (m_onChanged) m_onChanged();
}

void RemoveBondCommand::undo() {
    if (!m_mol || !m_valid) return;
    m_mol->insertBondWithId(m_savedBond);
    if (m_onChanged) m_onChanged();
}

SetBondOrderCommand::SetBondOrderCommand(Molecule* mol, BondId bondId, int newOrder,
                                         MoleculeChangedCallback onChanged)
    : QUndoCommand("Set Bond Order"), m_mol(mol), m_bondId(bondId),
      m_newOrder(newOrder), m_onChanged(std::move(onChanged)) {
    if (m_mol) {
        if (const Bond* b = m_mol->findBond(bondId)) {
            m_oldOrder = b->order;
        }
    }
}

void SetBondOrderCommand::redo() {
    if (!m_mol) return;
    m_mol->setBondOrder(m_bondId, m_newOrder);
    if (m_onChanged) m_onChanged();
}

void SetBondOrderCommand::undo() {
    if (!m_mol) return;
    m_mol->setBondOrder(m_bondId, m_oldOrder);
    if (m_onChanged) m_onChanged();
}

} // namespace rho
