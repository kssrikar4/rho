#pragma once

#include "project/ProjectDatabase.h"

#include <QDialog>
#include <cstdint>
#include <vector>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTableWidget;

namespace rho::ui {

class CalculationHistoryDialog : public QDialog {
    Q_OBJECT

public:
    explicit CalculationHistoryDialog(const project::ProjectDatabase& db, QWidget* parent = nullptr);

private slots:
    void onFilterChanged(const QString& text);
    void onSelectionChanged();
    void onCompareSelected();
    void onComputeInteractionEnergy();

private:
    void populateTable(const QString& filter);

    const project::ProjectDatabase& m_db;
    std::vector<project::CalculationRecord> m_records;

    QLineEdit* m_filterEdit = nullptr;
    QTableWidget* m_table = nullptr;
    QPlainTextEdit* m_inputView = nullptr;
    QPlainTextEdit* m_outputView = nullptr;
    QLabel* m_compareLabel = nullptr;
};

} // namespace rho::ui
