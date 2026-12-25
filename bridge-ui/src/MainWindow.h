#ifndef BRIDGE_UI_MAINWINDOW_H
#define BRIDGE_UI_MAINWINDOW_H

#include "ProjectDocument.h"
#include <QMainWindow>
#include <functional>

class QAction;
class QCloseEvent;
class QDockWidget;
class QLabel;
class QMenu;
class QToolBar;

namespace BridgeUI {

class CentralWorkspace;
class OutputConsole;
class ProjectTreeWidget;
class PropertyPanel;

// BeamBridge Qt 桌面主窗口（Issue #3）：
// 提供标准菜单栏、工具栏、中央工作区、左侧工程状态栏、右侧属性栏与底部终端窗口，
// 并实现新建/打开/保存/另存为/关闭工程及未保存修改提示等基础交互。
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum class UnsavedChoice {
        Save,
        Discard,
        Cancel
    };

    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

    // 公开核心操作方法（菜单、按钮与自动化测试均可直接调用）
    bool newProject();
    bool openProject();
    bool openProjectFile(const QString& filePath);
    bool saveProject();
    bool saveProjectAs();
    bool saveProjectToFile(const QString& filePath);
    bool closeCurrentProject();
    void resetDefaultLayout();

    // 状态与组件访问器（供模块联调及单元测试验证）
    const ProjectDocument& document() const { return m_document; }
    ProjectDocument& mutableDocument() { return m_document; }
    QDockWidget* leftDock() const { return m_leftDock; }
    QDockWidget* rightDock() const { return m_rightDock; }
    QDockWidget* bottomDock() const { return m_bottomDock; }
    ProjectTreeWidget* projectTree() const { return m_projectTree; }
    PropertyPanel* propertyPanel() const { return m_propertyPanel; }
    CentralWorkspace* centralWorkspace() const { return m_centralWorkspace; }
    OutputConsole* outputConsole() const { return m_outputConsole; }

    QAction* actionNew() const { return m_actNew; }
    QAction* actionOpen() const { return m_actOpen; }
    QAction* actionSave() const { return m_actSave; }
    QAction* actionSaveAs() const { return m_actSaveAs; }
    QAction* actionCloseProject() const { return m_actCloseProject; }

    // 测试注入钩子：未设置时使用标准 QMessageBox / QFileDialog
    void setUnsavedPromptHandler(std::function<UnsavedChoice(const QString&)> handler);
    void setOpenFileDialogHandler(std::function<QString()> handler);
    void setSaveFileDialogHandler(std::function<QString(const QString&)> handler);
    void setAlertSuppressForTesting(bool suppress);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onTreeObjectSelected(const QString& categoryKey, const QString& displayText);
    void onApplyPropertiesRequested(const BridgeUI::BasicProperties& props);
    void onPropertyEditCancelled();
    void onDockVisibilityChanged(const QString& dockTitle, bool visible);
    void onShowUsageGuide();
    void onShowAbout();

private:
    void setupCentralAndDocks();
    void setupMenusAndToolBar();
    void setupStatusBar();

    bool maybeSaveCurrentProject(const QString& actionDescription);
    UnsavedChoice askUnsavedChanges(const QString& actionDescription);
    void showErrorAlert(const QString& title, const QString& message);
    void refreshUiState();
    void updateWindowTitle();
    void logReservedFeature(const QString& featureName, const QString& detail);
    static QString ensureBridgeJsonSuffix(const QString& filePath);

    ProjectDocument m_document;

    // 布局组件
    CentralWorkspace* m_centralWorkspace = nullptr;
    QDockWidget* m_leftDock = nullptr;
    QDockWidget* m_rightDock = nullptr;
    QDockWidget* m_bottomDock = nullptr;
    ProjectTreeWidget* m_projectTree = nullptr;
    PropertyPanel* m_propertyPanel = nullptr;
    OutputConsole* m_outputConsole = nullptr;
    QToolBar* m_mainToolBar = nullptr;
    QLabel* m_statusProjectLabel = nullptr;
    QLabel* m_statusUnitLabel = nullptr;

    // 顶层菜单（文件、编辑、视图、建模、分析、结果、帮助）
    QMenu* m_fileMenu = nullptr;
    QMenu* m_editMenu = nullptr;
    QMenu* m_viewMenu = nullptr;
    QMenu* m_modelMenu = nullptr;
    QMenu* m_analysisMenu = nullptr;
    QMenu* m_resultMenu = nullptr;
    QMenu* m_helpMenu = nullptr;

    // 文件与基础动作
    QAction* m_actNew = nullptr;
    QAction* m_actOpen = nullptr;
    QAction* m_actSave = nullptr;
    QAction* m_actSaveAs = nullptr;
    QAction* m_actCloseProject = nullptr;
    QAction* m_actExit = nullptr;

    // 编辑 / 视图 / 建模 / 分析 / 结果动作
    QAction* m_actMarkModified = nullptr;
    QAction* m_actClearConsole = nullptr;
    QAction* m_actResetLayout = nullptr;
    QAction* m_actModelGeometry = nullptr;
    QAction* m_actModelMaterial = nullptr;
    QAction* m_actModelSupports = nullptr;
    QAction* m_actModelLoadCases = nullptr;
    QAction* m_actValidateModel = nullptr;
    QAction* m_actRunSolve = nullptr;
    QAction* m_actShowModelView = nullptr;
    QAction* m_actShowResultView = nullptr;
    QAction* m_actExportCsv = nullptr;
    QAction* m_actExportReport = nullptr;

    bool m_uiReady = false;
    bool m_suppressAlerts = false;
    QString m_lastDirectory;
    std::function<UnsavedChoice(const QString&)> m_unsavedPromptHandler;
    std::function<QString()> m_openFileDialogHandler;
    std::function<QString(const QString&)> m_saveFileDialogHandler;
};

} // namespace BridgeUI

#endif // BRIDGE_UI_MAINWINDOW_H
