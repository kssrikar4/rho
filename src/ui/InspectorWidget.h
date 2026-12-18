#pragma once

#include "core/Molecule.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;

namespace rho::ui {

class InspectorWidget : public QWidget {
    Q_OBJECT

public:
    explicit InspectorWidget(QWidget* parent = nullptr);

    void updateFromMolecule(const Molecule& mol);

signals:
    void nameChanged(const QString& name);
    void chargeChanged(int charge);
    void multiplicityChanged(int multiplicity);
    void atomCoordinateEdited(rho::AtomId id, rho::Vec3 newPos);
    void atomIsotopeEdited(rho::AtomId id, int massNumber);
    void atomFragmentEdited(rho::AtomId id, int fragmentId);
    void atomFrozenToggled(rho::AtomId id, bool frozen);

private:
    bool m_updating = false;
    QLineEdit* m_nameEdit = nullptr;
    QLabel* m_formulaLabel = nullptr;
    QLabel* m_massLabel = nullptr;
    QLabel* m_countsLabel = nullptr;
    QLabel* m_electronsLabel = nullptr;
    QSpinBox* m_chargeSpin = nullptr;
    QSpinBox* m_multSpin = nullptr;
    QLabel* m_spinStatusLabel = nullptr;
    QTableWidget* m_atomTable = nullptr;
};

} // namespace rho::ui
