#include "ui/ProjectExplorerWidget.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace rho::ui {

ProjectExplorerWidget::ProjectExplorerWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    m_projectLabel = new QLabel("No project open", this);
    m_projectLabel->setWordWrap(true);
    layout->addWidget(m_projectLabel);

    auto* btnRow = new QHBoxLayout();
    m_saveBtn = new QPushButton("Save Molecule", this);
    m_deleteBtn = new QPushButton("Delete", this);
    btnRow->addWidget(m_saveBtn);
    btnRow->addWidget(m_deleteBtn);
    layout->addLayout(btnRow);

    m_tree = new QTreeWidget(this);
    m_tree->setHeaderLabels({"Name", "Formula", "Atoms"});
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_tree->setRootIsDecorated(false);
    layout->addWidget(m_tree, 1);

    connect(m_saveBtn, &QPushButton::clicked, this,
            &ProjectExplorerWidget::saveCurrentMoleculeRequested);

    connect(m_deleteBtn, &QPushButton::clicked, this, [this]() {
        if (auto* item = m_tree->currentItem()) {
            const int64_t id = item->data(0, Qt::UserRole).toLongLong();
            if (id > 0) emit deleteMoleculeRequested(id);
        }
    });

    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int) {
        if (!item) return;
        const int64_t id = item->data(0, Qt::UserRole).toLongLong();
        if (id > 0) emit loadMoleculeRequested(id);
    });
}

void ProjectExplorerWidget::setProjectInfo(const QString& projectName, const QString& dbPath) {
    if (dbPath.isEmpty()) {
        m_projectLabel->setText("No project open (in-memory workspace)");
        m_saveBtn->setEnabled(false);
        m_deleteBtn->setEnabled(false);
    } else {
        m_projectLabel->setText(QString("<b>%1</b><br><small>%2</small>").arg(projectName, dbPath));
        m_saveBtn->setEnabled(true);
        m_deleteBtn->setEnabled(true);
    }
}

void ProjectExplorerWidget::setMolecules(const std::vector<project::MoleculeSummary>& molecules) {
    m_tree->clear();
    for (const auto& m : molecules) {
        auto* item = new QTreeWidgetItem(m_tree);
        item->setText(0, m.name);
        item->setText(1, m.formula);
        item->setText(2, QString::number(m.atomCount));
        item->setData(0, Qt::UserRole, static_cast<qint64>(m.id));
        item->setToolTip(0, QString("Charge: %1, Mult: %2\nUpdated: %3")
                                .arg(m.charge)
                                .arg(m.multiplicity)
                                .arg(m.updatedUtc));
    }
}

} // namespace rho::ui
