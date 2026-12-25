#ifndef BRIDGE_UI_OUTPUTCONSOLE_H
#define BRIDGE_UI_OUTPUTCONSOLE_H

#include <QWidget>

class QPlainTextEdit;
class QPushButton;

namespace BridgeUI {

// 底部终端/输出窗口：记录带时间戳与日志级别的基本操作信息。
class OutputConsole : public QWidget {
    Q_OBJECT

public:
    enum class Level {
        Info,
        Warning,
        Error
    };

    explicit OutputConsole(QWidget* parent = nullptr);

    void appendMessage(const QString& message, Level level = Level::Info);
    void clearOutput();
    QString plainText() const;

private:
    QPlainTextEdit* m_textEdit = nullptr;
    QPushButton* m_clearButton = nullptr;
};

} // namespace BridgeUI

#endif // BRIDGE_UI_OUTPUTCONSOLE_H
