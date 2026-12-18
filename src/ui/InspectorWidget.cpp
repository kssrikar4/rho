#include "ui/InspectorWidget.h"
#include "core/ElementData.h"
#include "core/MolecularProperties.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace rho::ui {

InspectorWidget::InspectorWidget(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(8);

    auto* summaryBox = new QGroupBox("Molecular Properties", this);
    auto* form = new QFormLayout(summaryBox);
    form->setContentsMargins(8, 8, 8, 8);

    m_nameEdit = new QLineEdit(summaryBox);
    m_formulaLabel = new QLabel("-", summaryBox);
    m_massLabel = new QLabel("-", summaryBox);
    m_countsLabel = new QLabel("0 atoms / 0 bonds", summaryBox);
    m_electronsLabel = new QLabel("0", summaryBox);

    m_chargeSpin = new QSpinBox(summaryBox);
    m_chargeSpin->setRange(-20, 20);

    m_multSpin = new QSpinBox(summaryBox);
    m_multSpin->setRange(1, 20);

    m_spinStatusLabel = new QLabel("Valid", summaryBox);

    form->addRow("Name:", m_nameEdit);
    form->addRow("Formula:", m_formulaLabel);
    form->addRow("Molar Mass:", m_massLabel);
    form->addRow("Topology:", m_countsLabel);
    form->addRow("Electrons:", m_electronsLabel);
    form->addRow("Charge:", m_chargeSpin);
    form->addRow("Multiplicity:", m_multSpin);
    form->addRow("Spin State:", m_spinStatusLabel);
    root->addWidget(summaryBox);

    auto* tableLabel = new QLabel("Cartesian Coordinates (Å)", this);
    root->addWidget(tableLabel);

    m_atomTable = new QTableWidget(this);
    m_atomTable->setColumnCount(8);
    m_atomTable->setHorizontalHeaderLabels({"#", "El", "X (Å)", "Y (Å)", "Z (Å)", "Iso", "Frag", "Frz"});
    m_atomTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_atomTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_atomTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_atomTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_atomTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_atomTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_atomTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    m_atomTable->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    m_atomTable->verticalHeader()->setVisible(false);
    root->addWidget(m_atomTable, 1);

    connect(m_nameEdit, &QLineEdit::editingFinished, this, [this]() {
        if (!m_updating) emit nameChanged(m_nameEdit->text());
    });
    connect(m_chargeSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) {
        if (!m_updating) emit chargeChanged(v);
    });
    connect(m_multSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) {
        if (!m_updating) emit multiplicityChanged(v);
    });

    connect(m_atomTable, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item) {
        if (m_updating || !item) return;
        const int row = item->row();
        auto* idItem = m_atomTable->item(row, 0);
        if (!idItem) return;
        const AtomId id = static_cast<AtomId>(idItem->data(Qt::UserRole).toULongLong());

        const int col = item->column();
        if (col == 7) {
            emit atomFrozenToggled(id, item->checkState() == Qt::Checked);
            return;
        }
        if (col == 5) {
            bool ok = false;
            const int iso = item->text().toInt(&ok);
            if (ok && iso >= 0) emit atomIsotopeEdited(id, iso);
            return;
        }
        if (col == 6) {
            bool ok = false;
            const int frag = item->text().toInt(&ok);
            if (ok && frag >= 1) emit atomFragmentEdited(id, frag);
            return;
        }
        if (col >= 2 && col <= 4) {
            bool okX = false, okY = false, okZ = false;
            const double x = m_atomTable->item(row, 2)->text().toDouble(&okX);
            const double y = m_atomTable->item(row, 3)->text().toDouble(&okY);
            const double z = m_atomTable->item(row, 4)->text().toDouble(&okZ);
            if (okX && okY && okZ) {
                emit atomCoordinateEdited(id, {x, y, z});
            }
        }
    });
}

void InspectorWidget::updateFromMolecule(const Molecule& mol) {
    m_updating = true;

    m_nameEdit->setText(mol.name());
    m_formulaLabel->setText(MolecularProperties::hillFormula(mol));
    m_massLabel->setText(QString("%1 g/mol").arg(MolecularProperties::molarMass(mol), 0, 'f', 4));
    m_countsLabel->setText(
        QString("%1 atoms / %2 bonds").arg(mol.atoms().size()).arg(mol.bonds().size()));
    m_electronsLabel->setText(QString::number(mol.totalElectrons()));
    m_chargeSpin->setValue(mol.charge());
    m_multSpin->setValue(mol.multiplicity());

    if (mol.atoms().empty()) {
        m_spinStatusLabel->setText("N/A");
        m_spinStatusLabel->setStyleSheet("");
    } else if (mol.isSpinMultiplicityValid()) {
        m_spinStatusLabel->setText("Consistent");
        m_spinStatusLabel->setStyleSheet("color: #4caf50; font-weight: bold;");
    } else {
        m_spinStatusLabel->setText("Inconsistent with electron count");
        m_spinStatusLabel->setStyleSheet("color: #e53935; font-weight: bold;");
    }

    const int n = static_cast<int>(mol.atoms().size());
    m_atomTable->setRowCount(n);
    for (int i = 0; i < n; ++i) {
        const auto& a = mol.atoms()[static_cast<size_t>(i)];
        const ElementInfo* el = ElementData::byAtomicNumber(a.atomicNumber);

        auto* idxItem = new QTableWidgetItem(QString::number(i + 1));
        idxItem->setFlags(idxItem->flags() & ~Qt::ItemIsEditable);
        idxItem->setData(Qt::UserRole, static_cast<qulonglong>(a.id));

        auto* elItem = new QTableWidgetItem(el ? el->symbol : QString::number(a.atomicNumber));
        elItem->setFlags(elItem->flags() & ~Qt::ItemIsEditable);

        auto* xItem = new QTableWidgetItem(QString::number(a.position.x, 'f', 6));
        auto* yItem = new QTableWidgetItem(QString::number(a.position.y, 'f', 6));
        auto* zItem = new QTableWidgetItem(QString::number(a.position.z, 'f', 6));
        auto* isoItem = new QTableWidgetItem(QString::number(a.isotopeMassNumber));
        auto* fragItem = new QTableWidgetItem(QString::number(a.fragmentId));

        auto* frzItem = new QTableWidgetItem();
        frzItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        frzItem->setCheckState(a.frozen ? Qt::Checked : Qt::Unchecked);

        m_atomTable->setItem(i, 0, idxItem);
        m_atomTable->setItem(i, 1, elItem);
        m_atomTable->setItem(i, 2, xItem);
        m_atomTable->setItem(i, 3, yItem);
        m_atomTable->setItem(i, 4, zItem);
        m_atomTable->setItem(i, 5, isoItem);
        m_atomTable->setItem(i, 6, fragItem);
        m_atomTable->setItem(i, 7, frzItem);
    }

    m_updating = false;
}

} // namespace rho::ui
