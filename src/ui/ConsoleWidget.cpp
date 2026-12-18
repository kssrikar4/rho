#include "ui/ConsoleWidget.h"

#include <QDateTime>
#include <QFontDatabase>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace rho::ui {

ConsoleWidget::ConsoleWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);

    m_text = new QPlainTextEdit(this);
    m_text->setReadOnly(true);
    m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_text->setMaximumBlockCount(2000);
    layout->addWidget(m_text);
}

void ConsoleWidget::appendInfo(const QString& message) {
    appendLine("INFO", message);
}

void ConsoleWidget::appendWarning(const QString& message) {
    appendLine("WARN", message);
}

void ConsoleWidget::appendError(const QString& message) {
    appendLine("ERROR", message);
}

void ConsoleWidget::appendLine(const QString& level, const QString& message) {
    const QString ts = QDateTime::currentDateTime().toString("HH:mm:ss");
    m_text->appendPlainText(QString("[%1] [%2] %3").arg(ts, level, message));
}

} // namespace rho::ui
