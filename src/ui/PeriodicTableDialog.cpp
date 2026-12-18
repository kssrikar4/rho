#include "ui/PeriodicTableDialog.h"
#include "core/ElementData.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace rho::ui {

PeriodicTableDialog::PeriodicTableDialog(int initialAtomicNumber, QWidget* parent)
    : QDialog(parent), m_selectedZ(initialAtomicNumber) {
    setWindowTitle("Periodic Table — Select Element");
    resize(820, 440);

    auto* root = new QVBoxLayout(this);
    m_infoLabel = new QLabel(this);
    m_infoLabel->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
    m_infoLabel->setMargin(6);
    root->addWidget(m_infoLabel);

    auto* grid = new QGridLayout();
    grid->setSpacing(2);

    auto categoryBg = [](ElementCategory cat) -> QString {
        switch (cat) {
        case ElementCategory::Nonmetal: return "#3a6ea5";
        case ElementCategory::NobleGas: return "#5b4b8a";
        case ElementCategory::AlkaliMetal: return "#8f3b3b";
        case ElementCategory::AlkalineEarth: return "#9c6b30";
        case ElementCategory::Metalloid: return "#3b7a6c";
        case ElementCategory::Halogen: return "#387d4b";
        case ElementCategory::TransitionMetal: return "#4c5a6e";
        case ElementCategory::PostTransition: return "#5c6b57";
        case ElementCategory::Lanthanide: return "#6e5570";
        case ElementCategory::Actinide: return "#754d58";
        }
        return "#444444";
    };

    for (const auto& el : ElementData::allElements()) {
        int row = el.period - 1;
        int col = el.group - 1;
        if (el.atomicNumber >= 57 && el.atomicNumber <= 70) {
            row = 8;
            col = 2 + (el.atomicNumber - 57);
        } else if (el.atomicNumber >= 89 && el.atomicNumber <= 102) {
            row = 9;
            col = 2 + (el.atomicNumber - 89);
        } else if (col < 0) {
            continue;
        }

        auto* btn = new QPushButton(QString("%1\n%2").arg(el.atomicNumber).arg(el.symbol), this);
        btn->setFixedSize(42, 38);
        btn->setToolTip(QString("%1 (%2) — %3 u")
                            .arg(el.name, el.symbol)
                            .arg(el.atomicMass, 0, 'f', 3));
        btn->setStyleSheet(QString(
            "QPushButton { background-color: %1; color: #f0f2f5; border: 1px solid #222; "
            "font-size: 10px; font-weight: bold; padding: 1px; }"
            "QPushButton:hover { border: 2px solid #ffcc44; }")
                               .arg(categoryBg(el.category)));

        const int z = el.atomicNumber;
        connect(btn, &QPushButton::clicked, this, [this, z]() {
            m_selectedZ = z;
            updateInfoLabel(z);
            accept();
        });
        grid->addWidget(btn, row, col);
    }

    grid->setRowMinimumHeight(7, 10);
    root->addLayout(grid);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);

    updateInfoLabel(m_selectedZ);
}

void PeriodicTableDialog::updateInfoLabel(int atomicNumber) {
    if (const ElementInfo* el = ElementData::byAtomicNumber(atomicNumber)) {
        m_infoLabel->setText(
            QString("<b>%1 (%2)</b> | Z = %3 | Mass = %4 u | r_cov = %5 Å | r_vdW = %6 Å | %7")
                .arg(el->name, el->symbol)
                .arg(el->atomicNumber)
                .arg(el->atomicMass, 0, 'f', 4)
                .arg(el->covalentRadius, 0, 'f', 2)
                .arg(el->vdwRadius, 0, 'f', 2)
                .arg(ElementData::categoryName(el->category)));
    }
}

} // namespace rho::ui
