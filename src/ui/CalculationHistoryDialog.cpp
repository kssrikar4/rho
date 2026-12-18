#include "ui/CalculationHistoryDialog.h"
#include "core/Units.h"

#include <QDialogButtonBox>
#include <QFontDatabase>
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

    auto* cmpBtn = new QPushButton("Compare Selected", this);
    topRow->addWidget(cmpBtn);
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

    QString html = "<b>Energy Comparison (relative to lowest selected):</b><br><br>";
    for (const auto& r : sel) {
        if (r.energyHartree) {
            const double dEh = *r.energyHartree - minE;
            const double dKcal = Units::hartreeToKcalMol(dEh);
            html += QString("• <b>#%1</b> (%2 / %3 / %4): <b>%5 Eh</b> | ΔE = +%6 kcal/mol<br>")
                        .arg(r.id)
                        .arg(r.engine, r.method, r.basisSet.isEmpty() ? "-" : r.basisSet)
                        .arg(*r.energyHartree, 0, 'f', 8)
                        .arg(dKcal, 0, 'f', 4);
        } else {
            html += QString("• <b>#%1</b> (%2 / %3): No energy recorded (%4)<br>")
                        .arg(r.id)
                        .arg(r.engine, r.method, r.status);
        }
    }
    m_compareLabel->setText(html);
}

} // namespace rho::ui
