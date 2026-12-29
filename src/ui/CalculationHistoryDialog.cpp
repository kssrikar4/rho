#include "ui/CalculationHistoryDialog.h"
#include "core/Units.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <limits>

namespace rho::ui {

CalculationHistoryDialog::CalculationHistoryDialog(const project::ProjectDatabase& db, QWidget* parent)
    : QDialog(parent), m_db(db) {
    setWindowTitle("Calculation History & Comparison");
    resize(1020, 680);

    m_records = m_db.listCalculations();

    auto* root = new QVBoxLayout(this);

    auto* topRow = new QHBoxLayout();
    topRow->addWidget(new QLabel("Filter:", this));
    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText("Search by engine, method, basis set, or status...");
    topRow->addWidget(m_filterEdit, 1);

    auto* cmpBtn = new QPushButton("Rank & Compare Selected", this);
    auto* eintBtn = new QPushButton("Interaction Energy (E_int)...", this);
    topRow->addWidget(cmpBtn);
    topRow->addWidget(eintBtn);
    root->addLayout(topRow);

    auto* splitter = new QSplitter(Qt::Vertical, this);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels(
        {"ID", "Engine", "Type", "Method", "Basis", "Status", "Energy (Eh)", "Timestamp (UTC)"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    splitter->addWidget(m_table);

    auto* bottomTabs = new QTabWidget(this);
    m_compareLabel = new QLabel("Select 2 or more calculations and click 'Compare Selected'.", this);
    m_compareLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_compareLabel->setWordWrap(true);
    m_compareLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_compareLabel->setMargin(8);
    bottomTabs->addTab(m_compareLabel, "Comparison");

    m_inputView = new QPlainTextEdit(this);
    m_inputView->setReadOnly(true);
    m_inputView->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    bottomTabs->addTab(m_inputView, "Original Input");

    m_outputView = new QPlainTextEdit(this);
    m_outputView->setReadOnly(true);
    m_outputView->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    bottomTabs->addTab(m_outputView, "Output / Errors");

    splitter->addWidget(bottomTabs);
    splitter->setSizes({340, 280});
    root->addWidget(splitter, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);

    connect(m_filterEdit, &QLineEdit::textChanged, this, &CalculationHistoryDialog::onFilterChanged);
    connect(m_table, &QTableWidget::itemSelectionChanged, this,
            &CalculationHistoryDialog::onSelectionChanged);
    connect(cmpBtn, &QPushButton::clicked, this, &CalculationHistoryDialog::onCompareSelected);
    connect(eintBtn, &QPushButton::clicked, this, &CalculationHistoryDialog::onComputeInteractionEnergy);

    populateTable({});
}

void CalculationHistoryDialog::populateTable(const QString& filter) {
    const QString f = filter.trimmed().toLower();
    m_table->setRowCount(0);

    for (const auto& r : m_records) {
        if (!f.isEmpty()) {
            const QString hay = QString("%1 %2 %3 %4 %5")
                                    .arg(r.engine, r.calcType, r.method, r.basisSet, r.status)
                                    .toLower();
            if (!hay.contains(f)) continue;
        }
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        auto* idItem = new QTableWidgetItem(QString::number(r.id));
        idItem->setData(Qt::UserRole, static_cast<qint64>(r.id));
        m_table->setItem(row, 0, idItem);
        m_table->setItem(row, 1, new QTableWidgetItem(r.engine));
        m_table->setItem(row, 2, new QTableWidgetItem(r.calcType));
        m_table->setItem(row, 3, new QTableWidgetItem(r.method));
        m_table->setItem(row, 4, new QTableWidgetItem(r.basisSet.isEmpty() ? "-" : r.basisSet));
        m_table->setItem(row, 5, new QTableWidgetItem(r.status));
        m_table->setItem(
            row, 6,
            new QTableWidgetItem(r.energyHartree ? QString::number(*r.energyHartree, 'f', 8) : "-"));
        m_table->setItem(row, 7, new QTableWidgetItem(r.createdUtc));
    }
}

void CalculationHistoryDialog::onFilterChanged(const QString& text) {
    populateTable(text);
}

void CalculationHistoryDialog::onSelectionChanged() {
    const auto rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) return;
    const int64_t id = m_table->item(rows.first().row(), 0)->data(Qt::UserRole).toLongLong();
    if (auto detail = m_db.loadCalculation(id)) {
        m_inputView->setPlainText(detail->inputText);
        m_outputView->setPlainText(
            detail->errorMessage.isEmpty()
                ? detail->outputText
                : QString("[ERROR]\n%1\n\n%2").arg(detail->errorMessage, detail->outputText));
    }
}

void CalculationHistoryDialog::onCompareSelected() {
    const auto rows = m_table->selectionModel()->selectedRows();
    if (rows.size() < 2) {
        m_compareLabel->setText("Select at least 2 calculations to compare.");
        return;
    }

    std::vector<project::CalculationRecord> sel;
    double minE = std::numeric_limits<double>::max();
    for (const auto& idx : rows) {
        const int64_t id = m_table->item(idx.row(), 0)->data(Qt::UserRole).toLongLong();
        for (const auto& r : m_records) {
            if (r.id == id) {
                sel.push_back(r);
                if (r.energyHartree) minE = std::min(minE, *r.energyHartree);
                break;
            }
        }
    }

    std::sort(sel.begin(), sel.end(), [](const auto& a, const auto& b) {
        if (a.energyHartree && b.energyHartree) return *a.energyHartree < *b.energyHartree;
        return a.energyHartree.has_value();
    });

    QString html = "<b>Stability Ranking & Energy Comparison (most stable first):</b><br><br>";
    int rank = 1;
    for (const auto& r : sel) {
        if (r.energyHartree) {
            const double dEh = *r.energyHartree - minE;
            const double dKcal = Units::hartreeToKcalMol(dEh);
            const double dKj = dKcal * 4.184;
            html += QString("%1. <b>#%2</b> (%3 / %4 / %5): <b>%6 Eh</b> | ΔE = +%7 kcal/mol (+%8 kJ/mol)<br>")
                        .arg(rank++)
                        .arg(r.id)
                        .arg(r.engine, r.method, r.basisSet.isEmpty() ? "-" : r.basisSet)
                        .arg(*r.energyHartree, 0, 'f', 8)
                        .arg(dKcal, 0, 'f', 4)
                        .arg(dKj, 0, 'f', 4);
        } else {
            html += QString("• <b>#%1</b> (%2 / %3): No energy recorded (%4)<br>")
                        .arg(r.id)
                        .arg(r.engine, r.method, r.status);
        }
    }
    m_compareLabel->setText(html);
}

void CalculationHistoryDialog::onComputeInteractionEnergy() {
    std::vector<project::CalculationRecord> valid;
    for (const auto& r : m_records) {
        if (r.energyHartree.has_value()) valid.push_back(r);
    }
    if (valid.size() < 3) {
        m_compareLabel->setText("At least 3 completed calculations with energies (Complex, Ligand, Metal) are required.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Interaction Energy (E_int = E_Complex - E_Ligand - E_Metal)");
    auto* form = new QFormLayout(&dlg);
    auto* complexCb = new QComboBox(&dlg);
    auto* ligandCb = new QComboBox(&dlg);
    auto* metalCb = new QComboBox(&dlg);

    for (size_t i = 0; i < valid.size(); ++i) {
        const auto& r = valid[i];
        const QString lbl = QString("#%1 | %2 | %3/%4 | %5 Eh")
                                .arg(r.id)
                                .arg(r.engine, r.method, r.basisSet.isEmpty() ? "-" : r.basisSet)
                                .arg(*r.energyHartree, 0, 'f', 6);
        complexCb->addItem(lbl, static_cast<int>(i));
        ligandCb->addItem(lbl, static_cast<int>(i));
        metalCb->addItem(lbl, static_cast<int>(i));
    }
    ligandCb->setCurrentIndex(1);
    metalCb->setCurrentIndex(2);

    form->addRow("Complex (E_Complex):", complexCb);
    form->addRow("Ligand (E_Ligand):", ligandCb);
    form->addRow("Metal / Fragment (E_Metal):", metalCb);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted) return;

    const auto& rC = valid[static_cast<size_t>(complexCb->currentData().toInt())];
    const auto& rL = valid[static_cast<size_t>(ligandCb->currentData().toInt())];
    const auto& rM = valid[static_cast<size_t>(metalCb->currentData().toInt())];

    const double eIntEh = *rC.energyHartree - (*rL.energyHartree + *rM.energyHartree);
    const double eIntKcal = Units::hartreeToKcalMol(eIntEh);
    const double eIntKj = eIntKcal * 4.184;

    m_compareLabel->setText(
        QString("<b>Interaction Energy Calculation:</b><br><br>"
                "E_Complex (#%1): %2 Eh<br>"
                "E_Ligand (#%3): %4 Eh<br>"
                "E_Metal (#%5): %6 Eh<br><br>"
                "<b>E_int = E_Complex − (E_Ligand + E_Metal) = %7 Eh</b><br>"
                "<b>%8 kcal/mol | %9 kJ/mol</b>")
            .arg(rC.id).arg(*rC.energyHartree, 0, 'f', 8)
            .arg(rL.id).arg(*rL.energyHartree, 0, 'f', 8)
            .arg(rM.id).arg(*rM.energyHartree, 0, 'f', 8)
            .arg(eIntEh, 0, 'f', 8)
            .arg(eIntKcal, 0, 'f', 4)
            .arg(eIntKj, 0, 'f', 4));
}

} // namespace rho::ui
