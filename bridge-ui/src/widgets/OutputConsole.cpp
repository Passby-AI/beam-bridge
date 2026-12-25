#include "widgets/OutputConsole.h"

#include <QDateTime>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QVBoxLayout>

namespace BridgeUI {

OutputConsole::OutputConsole(QWidget* parent)
    : QWidget(parent)
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(6, 4, 6, 6);
    rootLayout->setSpacing(4);

    auto* headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(0, 0, 0, 0);

    auto* titleLabel = new QLabel(QStringLiteral("操作日志与状态终端"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #334155;"));

    m_clearButton = new QPushButton(QStringLiteral("清空输出"), this);
    m_clearButton->setObjectName(QStringLiteral("btnClearConsole"));
    m_clearButton->setFixedHeight(24);
    connect(m_clearButton, &QPushButton::clicked, this, &OutputConsole::clearOutput);

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_clearButton);

    m_textEdit = new QPlainTextEdit(this);
    m_textEdit->setObjectName(QStringLiteral("outputConsoleText"));
    m_textEdit->setReadOnly(true);
    m_textEdit->setMaximumBlockCount(2000);
    m_textEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_textEdit->setPlaceholderText(QStringLiteral("此处显示工程操作、面板切换、参数校验与求解状态日志..."));
    m_textEdit->setStyleSheet(QStringLiteral(
        "QPlainTextEdit {"
        "  background-color: #0f172a;"
        "  color: #e2e8f0;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 3px;"
        "  padding: 4px;"
        "}"
    ));

    rootLayout->addLayout(headerLayout);
    rootLayout->addWidget(m_textEdit, 1);
}

void OutputConsole::appendMessage(const QString& message, Level level)
{
    QString tag = QStringLiteral("INFO");
    if (level == Level::Warning) {
        tag = QStringLiteral("WARN");
    } else if (level == Level::Error) {
        tag = QStringLiteral("ERROR");
    }

    const QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    const QString line = QStringLiteral("[%1] [%2] %3").arg(timestamp, tag, message);
    m_textEdit->appendPlainText(line);

    if (QScrollBar* sb = m_textEdit->verticalScrollBar()) {
        sb->setValue(sb->maximum());
    }
}

void OutputConsole::clearOutput()
{
    m_textEdit->clear();
}

QString OutputConsole::plainText() const
{
    return m_textEdit->toPlainText();
}

} // namespace BridgeUI
