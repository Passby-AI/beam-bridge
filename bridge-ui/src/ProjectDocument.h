#ifndef BRIDGE_UI_PROJECTDOCUMENT_H
#define BRIDGE_UI_PROJECTDOCUMENT_H

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

namespace BridgeUI {

struct SupportSummary {
    double xM = 0.0;
    QString type; // "Roller" or "Fixed"
};

// 界面层轻量参数快照，全部沿用 docs/Interfaces.md 规定的工程输入单位：
// 长度 m、弹性模量 GPa、密度 kg/m^3、容许应力 MPa。
struct BasicProperties {
    QString title;
    QString note;
    double primarySpanM = 10.0;
    double nElemPerM = 1.0;
    double modulusGPa = 30.0;
    double densityKgM3 = 2500.0;
    double allowStressMPa = 0.0;
    QString sectionType = QStringLiteral("Rect");
    double widthM = 0.3;
    double heightM = 0.6;
};

struct ProjectSummary {
    bool isOpen = false;
    bool isModified = false;
    int modelVersion = 0;
    bool resultValid = false;
    QString schema;
    QString filePath;
    QString displayName;
    BasicProperties props;
    QVector<double> spansM;
    QVector<SupportSummary> supports;
    QStringList basicCaseNames;
    QStringList combineCaseNames;

    double totalLengthM() const;
};

// 轻量级 UI 工程文档容器：
// 负责维护当前打开的 .bridge.json（BeamBridge/1.0）工程状态、脏标记与文件读写。
// 不包含有限元计算或网格划分逻辑，后续联调阶段由集成层 BridgeService 接管求解与结果快照。
class ProjectDocument {
public:
    static constexpr const char* kSupportedSchema = "BeamBridge/1.0";

    ProjectDocument() = default;

    bool isOpen() const { return m_open; }
    bool isModified() const { return m_modified; }
    bool hasFilePath() const { return !m_filePath.isEmpty(); }
    int modelVersion() const { return m_modelVersion; }
    bool isResultValid() const { return m_resultValid; }

    QString filePath() const { return m_filePath; }
    QString displayName() const;
    ProjectSummary summary() const;
    QJsonObject rawJson() const { return m_root; }

    // 创建默认简支梁工程（10 m，E=30 GPa，矩形截面 0.3 m x 0.6 m，工况 Q）。
    void createNew(const QString& title = QStringLiteral("未命名梁桥工程"));

    // 先解析到临时对象并校验格式与 schema，失败时返回 false（E006）且保持原工程不变。
    bool loadFromFile(const QString& filePath, QString* errorMessage = nullptr);

    // 写入 UTF-8 格式的 .bridge.json；失败返回 false（E006）。
    bool saveToFile(const QString& filePath, QString* errorMessage = nullptr);

    // 校验并应用右侧属性面板提交的参数；失败返回 false（E002）且保持原工程不变。
    bool applyBasicProperties(const BasicProperties& props, QString* errorMessage = nullptr);

    // 仅用于状态标记（如外部编辑动作）。
    void markModified();

    // 关闭当前工程并清空内存状态。
    void close();

private:
    static QJsonObject buildDefaultJson(const QString& title);
    static bool validateLoadedJson(const QJsonObject& obj, QString* errorMessage);

    bool m_open = false;
    bool m_modified = false;
    int m_modelVersion = 0;
    bool m_resultValid = false;
    QString m_filePath;
    QJsonObject m_root;
};

} // namespace BridgeUI

#endif // BRIDGE_UI_PROJECTDOCUMENT_H
