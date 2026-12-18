#pragma once

#include <QDialog>

class QLabel;

namespace rho::ui {

class PeriodicTableDialog : public QDialog {
    Q_OBJECT

public:
    explicit PeriodicTableDialog(int initialAtomicNumber = 6, QWidget* parent = nullptr);
    int selectedAtomicNumber() const { return m_selectedZ; }

private:
    void updateInfoLabel(int atomicNumber);

    int m_selectedZ = 6;
    QLabel* m_infoLabel = nullptr;
};

} // namespace rho::ui
