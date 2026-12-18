#pragma once

#include <QWidget>

class QPlainTextEdit;

namespace rho::ui {

class ConsoleWidget : public QWidget {
    Q_OBJECT

public:
    explicit ConsoleWidget(QWidget* parent = nullptr);

    void appendInfo(const QString& message);
    void appendWarning(const QString& message);
    void appendError(const QString& message);

private:
    void appendLine(const QString& level, const QString& message);
    QPlainTextEdit* m_text = nullptr;
};

} // namespace rho::ui
