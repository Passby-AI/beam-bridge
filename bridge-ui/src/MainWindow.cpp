#include "MainWindow.h"

#include "widgets/CentralWorkspace.h"
#include "widgets/OutputConsole.h"
#include "widgets/ProjectTreeWidget.h"
#include "widgets/PropertyPanel.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>

namespace BridgeUI {

namespace {
const QString kAppName = QStringLiteral("BeamBridge");
const QString kFileFilter = QStringLiteral("BeamBridge 工程文件 (*.bridge.json);;JSON 文件 (*.json);;所有文件 (*.*)");
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_lastDirectory(QDir::currentPath())
{
    resize(1280, 820);
    setMinimumSize(900, 600);
    setDockNestingEnabled(true);

    setupCentralAndDocks();
    setupMenusAndToolBar();
    setupStatusBar();

    resetDefaultLayout();
    refreshUiState();

    m_uiReady = true;
    m_outputConsole->appendMessage(
        QStringLiteral("BeamBridge Qt 主界面启动完成。支持新建（Ctrl+N）或打开（Ctrl+O）.bridge.json 工程。"));
}

void MainWindow::setupCentralAndDocks()
{
    // 中央工作区：预留桥梁模型及计算结果显示区域
    m_centralWorkspace = new CentralWorkspace(this);
    m_centralWorkspace->setObjectName(QStringLiteral("centralWorkspace"));
    setCentralWidget(m_centralWorkspace);

    connect(m_centralWorkspace, &CentralWorkspace::newProjectRequested, this, &MainWindow::newProject);
    connect(m_centralWorkspace, &CentralWorkspace::openProjectRequested, this, &MainWindow::openProject);

    // 左侧状态栏：预留工程及各级对象展示
    m_leftDock = new QDockWidget(QStringLiteral("工程状态栏"), this);
    m_leftDock->setObjectName(QStringLiteral("dockProjectStatus"));
    m_leftDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_leftDock->setFeatures(QDockWidget::DockWidgetClosable |
                            QDockWidget::DockWidgetMovable |
                            QDockWidget::DockWidgetFloatable);
    m_projectTree = new ProjectTreeWidget(m_leftDock);
    m_leftDock->setWidget(m_projectTree);
    m_leftDock->setMinimumWidth(220);
    addDockWidget(Qt::LeftDockWidgetArea, m_leftDock);

    connect(m_projectTree, &ProjectTreeWidget::objectSelected,
            this, &MainWindow::onTreeObjectSelected);
    connect(m_leftDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        onDockVisibilityChanged(QStringLiteral("工程状态栏"), visible);
    });

    // 右侧属性栏：预留模型参数及属性编辑区域
    m_rightDock = new QDockWidget(QStringLiteral("属性栏"), this);
    m_rightDock->setObjectName(QStringLiteral("dockPropertyPanel"));
    m_rightDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_rightDock->setFeatures(QDockWidget::DockWidgetClosable |
                             QDockWidget::DockWidgetMovable |
                             QDockWidget::DockWidgetFloatable);
    m_propertyPanel = new PropertyPanel(m_rightDock);
    m_rightDock->setWidget(m_propertyPanel);
    m_rightDock->setMinimumWidth(260);
    addDockWidget(Qt::RightDockWidgetArea, m_rightDock);

    connect(m_propertyPanel, &PropertyPanel::applyRequested,
            this, &MainWindow::onApplyPropertiesRequested);
    connect(m_propertyPanel, &PropertyPanel::editCancelled,
            this, &MainWindow::onPropertyEditCancelled);
    connect(m_rightDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        onDockVisibilityChanged(QStringLiteral("属性栏"), visible);
    });

    // 底部终端窗口：显示当前状态和输出信息
    m_bottomDock = new QDockWidget(QStringLiteral("终端窗口"), this);
    m_bottomDock->setObjectName(QStringLiteral("dockOutputTerminal"));
    m_bottomDock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_bottomDock->setFeatures(QDockWidget::DockWidgetClosable |
                              QDockWidget::DockWidgetMovable |
                              QDockWidget::DockWidgetFloatable);
    m_outputConsole = new OutputConsole(m_bottomDock);
    m_bottomDock->setWidget(m_outputConsole);
    m_bottomDock->setMinimumHeight(130);
    addDockWidget(Qt::BottomDockWidgetArea, m_bottomDock);

    connect(m_bottomDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        onDockVisibilityChanged(QStringLiteral("终端窗口"), visible);
    });

    // 底部终端占据左右下角区域下方，左右侧边栏延展至底部上方
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
}

void MainWindow::setupMenusAndToolBar()
{
    // 1. 文件菜单：新建、打开、保存、另存为、关闭当前工程、退出
    m_fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));
    m_fileMenu->setObjectName(QStringLiteral("menuFile"));

    m_actNew = new QAction(style()->standardIcon(QStyle::SP_FileIcon),
                           QStringLiteral("新建工程(&N)"), this);
    m_actNew->setObjectName(QStringLiteral("actionNewProject"));
    m_actNew->setShortcut(QKeySequence::New); // Ctrl+N
    m_actNew->setStatusTip(QStringLiteral("新建一个默认梁桥分析工程 (Ctrl+N)"));
    connect(m_actNew, &QAction::triggered, this, &MainWindow::newProject);

    m_actOpen = new QAction(style()->standardIcon(QStyle::SP_DirOpenIcon),
                            QStringLiteral("打开工程(&O)..."), this);
    m_actOpen->setObjectName(QStringLiteral("actionOpenProject"));
    m_actOpen->setShortcut(QKeySequence::Open); // Ctrl+O
    m_actOpen->setStatusTip(QStringLiteral("打开已有的 .bridge.json 工程文件 (Ctrl+O)"));
    connect(m_actOpen, &QAction::triggered, this, &MainWindow::openProject);

    m_actSave = new QAction(style()->standardIcon(QStyle::SP_DialogSaveButton),
                            QStringLiteral("保存工程(&S)"), this);
    m_actSave->setObjectName(QStringLiteral("actionSaveProject"));
    m_actSave->setShortcut(QKeySequence::Save); // Ctrl+S
    m_actSave->setStatusTip(QStringLiteral("保存当前工程文件 (Ctrl+S)"));
    connect(m_actSave, &QAction::triggered, this, &MainWindow::saveProject);

    m_actSaveAs = new QAction(QStringLiteral("另存为(&A)..."), this);
    m_actSaveAs->setObjectName(QStringLiteral("actionSaveProjectAs"));
    m_actSaveAs->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S)); // Ctrl+Shift+S
    m_actSaveAs->setStatusTip(QStringLiteral("将当前工程另存为新的 .bridge.json 文件 (Ctrl+Shift+S)"));
    connect(m_actSaveAs, &QAction::triggered, this, &MainWindow::saveProjectAs);

    m_actCloseProject = new QAction(style()->standardIcon(QStyle::SP_DialogCloseButton),
                                    QStringLiteral("关闭当前工程(&C)"), this);
    m_actCloseProject->setObjectName(QStringLiteral("actionCloseProject"));
    m_actCloseProject->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_W));
    m_actCloseProject->setStatusTip(QStringLiteral("关闭当前打开的工程"));
    connect(m_actCloseProject, &QAction::triggered, this, &MainWindow::closeCurrentProject);

    m_actExit = new QAction(QStringLiteral("退出(&X)"), this);
    m_actExit->setObjectName(QStringLiteral("actionExit"));
    m_actExit->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    m_actExit->setStatusTip(QStringLiteral("退出 BeamBridge 应用程序"));
    connect(m_actExit, &QAction::triggered, this, &QWidget::close);

    m_fileMenu->addAction(m_actNew);
    m_fileMenu->addAction(m_actOpen);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actSave);
    m_fileMenu->addAction(m_actSaveAs);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actCloseProject);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_actExit);

    // 2. 编辑菜单
    m_editMenu = menuBar()->addMenu(QStringLiteral("编辑(&E)"));
    m_editMenu->setObjectName(QStringLiteral("menuEdit"));

    auto* actUndo = m_editMenu->addAction(QStringLiteral("撤销(&U)"));
    actUndo->setShortcut(QKeySequence::Undo);
    connect(actUndo, &QAction::triggered, this, [this]() {
        logReservedFeature(QStringLiteral("撤销"), QStringLiteral("历史命令栈将在前处理联调阶段接入。"));
    });

    auto* actRedo = m_editMenu->addAction(QStringLiteral("重做(&R)"));
    actRedo->setShortcut(QKeySequence::Redo);
    connect(actRedo, &QAction::triggered, this, [this]() {
        logReservedFeature(QStringLiteral("重做"), QStringLiteral("历史命令栈将在前处理联调阶段接入。"));
    });

    m_editMenu->addSeparator();

    m_actMarkModified = m_editMenu->addAction(QStringLiteral("标记工程已修改"));
    m_actMarkModified->setStatusTip(QStringLiteral("手动将当前工程标记为未保存状态（用于交互验证）"));
    connect(m_actMarkModified, &QAction::triggered, this, [this]() {
        if (!m_document.isOpen()) {
            return;
        }
        m_document.markModified();
        refreshUiState();
        m_outputConsole->appendMessage(QStringLiteral("工程已标记为存在未保存修改。"), OutputConsole::Level::Warning);
    });

    m_actClearConsole = m_editMenu->addAction(QStringLiteral("清空终端输出"));
    connect(m_actClearConsole, &QAction::triggered, m_outputConsole, &OutputConsole::clearOutput);

    // 3. 视图菜单（控制各侧边面板显示与隐藏 + 布局恢复）
    m_viewMenu = menuBar()->addMenu(QStringLiteral("视图(&V)"));
    m_viewMenu->setObjectName(QStringLiteral("menuView"));

    QAction* toggleLeft = m_leftDock->toggleViewAction();
    toggleLeft->setText(QStringLiteral("显示左侧工程状态栏"));
    QAction* toggleRight = m_rightDock->toggleViewAction();
    toggleRight->setText(QStringLiteral("显示右侧属性栏"));
    QAction* toggleBottom = m_bottomDock->toggleViewAction();
    toggleBottom->setText(QStringLiteral("显示底部终端窗口"));

    m_viewMenu->addAction(toggleLeft);
    m_viewMenu->addAction(toggleRight);
    m_viewMenu->addAction(toggleBottom);
    m_viewMenu->addSeparator();

    m_actResetLayout = m_viewMenu->addAction(QStringLiteral("恢复默认面板布局"));
    connect(m_actResetLayout, &QAction::triggered, this, [this]() {
        resetDefaultLayout();
        m_outputConsole->appendMessage(QStringLiteral("已恢复主界面默认面板布局。"));
    });

    // 4. 建模菜单（前处理面板入口预留）
    m_modelMenu = menuBar()->addMenu(QStringLiteral("建模(&M)"));
    m_modelMenu->setObjectName(QStringLiteral("menuModel"));

    m_actModelGeometry = m_modelMenu->addAction(QStringLiteral("桥梁跨径与网格..."));
    connect(m_actModelGeometry, &QAction::triggered, this, [this]() {
        m_rightDock->show();
        m_propertyPanel->focusCategory(QStringLiteral("geometry"));
        m_centralWorkspace->showTab(CentralWorkspace::ModelViewTab);
        m_outputConsole->appendMessage(QStringLiteral("切换到建模参数：桥梁跨径与网格。"));
    });

    m_actModelMaterial = m_modelMenu->addAction(QStringLiteral("材料与截面参数..."));
    connect(m_actModelMaterial, &QAction::triggered, this, [this]() {
        m_rightDock->show();
        m_propertyPanel->focusCategory(QStringLiteral("material"));
        m_outputConsole->appendMessage(QStringLiteral("切换到建模参数：材料与截面。"));
    });

    m_actModelSupports = m_modelMenu->addAction(QStringLiteral("支座与边界条件..."));
    connect(m_actModelSupports, &QAction::triggered, this, [this]() {
        m_rightDock->show();
        m_propertyPanel->focusCategory(QStringLiteral("supports"));
        logReservedFeature(QStringLiteral("支座编辑面板"), QStringLiteral("完整支座编辑界面待前处理模块接入。"));
    });

    m_actModelLoadCases = m_modelMenu->addAction(QStringLiteral("荷载与工况设置..."));
    connect(m_actModelLoadCases, &QAction::triggered, this, [this]() {
        m_rightDock->show();
        m_propertyPanel->focusCategory(QStringLiteral("loadcases"));
        logReservedFeature(QStringLiteral("工况设置面板"), QStringLiteral("基本工况与荷载组合编辑待前处理模块接入。"));
    });

    // 5. 分析菜单（求解器与校验入口预留）
    m_analysisMenu = menuBar()->addMenu(QStringLiteral("分析(&A)"));
    m_analysisMenu->setObjectName(QStringLiteral("menuAnalysis"));

    m_actValidateModel = m_analysisMenu->addAction(QStringLiteral("校验模型参数"));
    connect(m_actValidateModel, &QAction::triggered, this, [this]() {
        logReservedFeature(QStringLiteral("模型完整性校验"),
                           QStringLiteral("后续联调将调用 BridgeCore::BeamSolver::validate 进行求解前预检。"));
    });

    m_actRunSolve = m_analysisMenu->addAction(QStringLiteral("运行静力求解"));
    m_actRunSolve->setShortcut(QKeySequence(Qt::Key_F5));
    connect(m_actRunSolve, &QAction::triggered, this, [this]() {
        logReservedFeature(QStringLiteral("静力求解 (F5)"),
                           QStringLiteral("后续联调将通过 BridgeService 调用 BridgeCore::BeamSolver::solve。"));
    });

    // 6. 结果菜单（后处理视图与导出入口预留）
    m_resultMenu = menuBar()->addMenu(QStringLiteral("结果(&R)"));
    m_resultMenu->setObjectName(QStringLiteral("menuResult"));

    m_actShowModelView = m_resultMenu->addAction(QStringLiteral("切换至桥梁模型视图"));
    connect(m_actShowModelView, &QAction::triggered, this, [this]() {
        m_centralWorkspace->showTab(CentralWorkspace::ModelViewTab);
        m_outputConsole->appendMessage(QStringLiteral("中央工作区已切换至“桥梁模型视图”。"));
    });

    m_actShowResultView = m_resultMenu->addAction(QStringLiteral("切换至计算结果视图"));
    connect(m_actShowResultView, &QAction::triggered, this, [this]() {
        m_centralWorkspace->showTab(CentralWorkspace::ResultViewTab);
        m_outputConsole->appendMessage(QStringLiteral("中央工作区已切换至“计算结果视图（预留）”。"));
    });

    m_resultMenu->addSeparator();

    m_actExportCsv = m_resultMenu->addAction(QStringLiteral("导出 CSV 结果表..."));
    connect(m_actExportCsv, &QAction::triggered, this, [this]() {
        logReservedFeature(QStringLiteral("导出 CSV 结果表"),
                           QStringLiteral("当前尚无有效求解结果 [E007]，待集成层与后处理联调后启用。"));
    });

    m_actExportReport = m_resultMenu->addAction(QStringLiteral("导出计算报告..."));
    connect(m_actExportReport, &QAction::triggered, this, [this]() {
        logReservedFeature(QStringLiteral("导出计算报告"),
                           QStringLiteral("TXT/HTML 报告导出待集成层 BridgeModelIO 接入。"));
    });

    // 7. 帮助菜单
    m_helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    m_helpMenu->setObjectName(QStringLiteral("menuHelp"));

    auto* actGuide = m_helpMenu->addAction(QStringLiteral("界面使用说明"));
    connect(actGuide, &QAction::triggered, this, &MainWindow::onShowUsageGuide);

    auto* actAbout = m_helpMenu->addAction(QStringLiteral("关于 BeamBridge"));
    connect(actAbout, &QAction::triggered, this, &MainWindow::onShowAbout);

    // 主工具栏（快捷入口）
    m_mainToolBar = addToolBar(QStringLiteral("常用工具"));
    m_mainToolBar->setObjectName(QStringLiteral("mainToolBar"));
    m_mainToolBar->setMovable(true);
    m_mainToolBar->addAction(m_actNew);
    m_mainToolBar->addAction(m_actOpen);
    m_mainToolBar->addAction(m_actSave);
    m_mainToolBar->addAction(m_actCloseProject);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_actShowModelView);
    m_mainToolBar->addAction(m_actShowResultView);
}

void MainWindow::setupStatusBar()
{
    m_statusProjectLabel = new QLabel(QStringLiteral("当前工程：无"), this);
    m_statusUnitLabel = new QLabel(
        QStringLiteral("单位约定：m / GPa / kN / kN·m / mm / MPa"), this);
    m_statusUnitLabel->setStyleSheet(QStringLiteral("color: #475569; padding-right: 6px;"));

    statusBar()->addWidget(m_statusProjectLabel, 1);
    statusBar()->addPermanentWidget(m_statusUnitLabel);
}

void MainWindow::resetDefaultLayout()
{
    m_leftDock->setFloating(false);
    m_rightDock->setFloating(false);
    m_bottomDock->setFloating(false);

    addDockWidget(Qt::LeftDockWidgetArea, m_leftDock);
    addDockWidget(Qt::RightDockWidgetArea, m_rightDock);
    addDockWidget(Qt::BottomDockWidgetArea, m_bottomDock);

    m_leftDock->show();
    m_rightDock->show();
    m_bottomDock->show();

    resizeDocks({m_leftDock, m_rightDock}, {250, 310}, Qt::Horizontal);
    resizeDocks({m_bottomDock}, {175}, Qt::Vertical);
}

bool MainWindow::newProject()
{
    if (!maybeSaveCurrentProject(QStringLiteral("新建工程"))) {
        m_outputConsole->appendMessage(QStringLiteral("已取消新建工程操作。"));
        return false;
    }

    m_document.createNew();
    refreshUiState();
    m_centralWorkspace->showTab(CentralWorkspace::ModelViewTab);
    m_outputConsole->appendMessage(
        QStringLiteral("已新建工程“%1”（默认 10 m 简支梁模板，Schema %2）。")
            .arg(m_document.displayName(), QString::fromLatin1(ProjectDocument::kSupportedSchema)));
    statusBar()->showMessage(QStringLiteral("已新建工程"), 3000);
    return true;
}

bool MainWindow::openProject()
{
    if (!maybeSaveCurrentProject(QStringLiteral("打开其他工程"))) {
        m_outputConsole->appendMessage(QStringLiteral("已取消打开工程操作。"));
        return false;
    }

    QString path;
    if (m_openFileDialogHandler) {
        path = m_openFileDialogHandler();
    } else {
        path = QFileDialog::getOpenFileName(
            this,
            QStringLiteral("打开 BeamBridge 工程"),
            m_lastDirectory,
            kFileFilter);
    }

    if (path.isEmpty()) {
        m_outputConsole->appendMessage(QStringLiteral("未选择工程文件，取消打开。"));
        return false;
    }

    return openProjectFile(path);
}

bool MainWindow::openProjectFile(const QString& filePath)
{
    QString err;
    if (!m_document.loadFromFile(filePath, &err)) {
        m_outputConsole->appendMessage(
            QStringLiteral("打开工程失败（原工程已保留）：%1").arg(err),
            OutputConsole::Level::Error);
        showErrorAlert(QStringLiteral("打开工程失败"), err);
        return false;
    }

    m_lastDirectory = QFileInfo(filePath).absolutePath();
    refreshUiState();
    m_centralWorkspace->showTab(CentralWorkspace::ModelViewTab);
    m_outputConsole->appendMessage(
        QStringLiteral("已打开工程“%1”（路径：%2）。")
            .arg(m_document.displayName(), filePath));
    statusBar()->showMessage(QStringLiteral("已打开工程：%1").arg(m_document.displayName()), 3000);
    return true;
}

bool MainWindow::saveProject()
{
    if (!m_document.isOpen()) {
        m_outputConsole->appendMessage(
            QStringLiteral("当前没有打开的工程，无法执行保存。"),
            OutputConsole::Level::Warning);
        return false;
    }

    if (!m_document.hasFilePath()) {
        return saveProjectAs();
    }

    return saveProjectToFile(m_document.filePath());
}

bool MainWindow::saveProjectAs()
{
    if (!m_document.isOpen()) {
        m_outputConsole->appendMessage(
            QStringLiteral("当前没有打开的工程，无法执行另存为。"),
            OutputConsole::Level::Warning);
        return false;
    }

    const QString suggested = m_document.hasFilePath()
                                  ? m_document.filePath()
                                  : QDir(m_lastDirectory).filePath(
                                        m_document.displayName() + QStringLiteral(".bridge.json"));

    QString path;
    if (m_saveFileDialogHandler) {
        path = m_saveFileDialogHandler(suggested);
    } else {
        path = QFileDialog::getSaveFileName(
            this,
            QStringLiteral("工程另存为"),
            suggested,
            kFileFilter);
    }

    if (path.isEmpty()) {
        m_outputConsole->appendMessage(QStringLiteral("已取消工程另存为操作。"));
        return false;
    }

    return saveProjectToFile(ensureBridgeJsonSuffix(path));
}

bool MainWindow::saveProjectToFile(const QString& filePath)
{
    QString err;
    if (!m_document.saveToFile(filePath, &err)) {
        m_outputConsole->appendMessage(
            QStringLiteral("保存工程失败：%1").arg(err),
            OutputConsole::Level::Error);
        showErrorAlert(QStringLiteral("保存工程失败"), err);
        return false;
    }

    m_lastDirectory = QFileInfo(filePath).absolutePath();
    refreshUiState();
    m_outputConsole->appendMessage(
        QStringLiteral("已保存工程“%1”至 %2。").arg(m_document.displayName(), filePath));
    statusBar()->showMessage(QStringLiteral("工程已保存"), 3000);
    return true;
}

bool MainWindow::closeCurrentProject()
{
    if (!m_document.isOpen()) {
        m_outputConsole->appendMessage(QStringLiteral("当前无打开工程，无需关闭。"));
        return true;
    }

    const QString name = m_document.displayName();
    if (!maybeSaveCurrentProject(QStringLiteral("关闭当前工程"))) {
        m_outputConsole->appendMessage(QStringLiteral("已取消关闭工程“%1”。").arg(name));
        return false;
    }

    m_document.close();
    refreshUiState();
    m_outputConsole->appendMessage(QStringLiteral("已关闭工程“%1”。").arg(name));
    statusBar()->showMessage(QStringLiteral("工程已关闭"), 3000);
    return true;
}

void MainWindow::setUnsavedPromptHandler(std::function<UnsavedChoice(const QString&)> handler)
{
    m_unsavedPromptHandler = std::move(handler);
}

void MainWindow::setOpenFileDialogHandler(std::function<QString()> handler)
{
    m_openFileDialogHandler = std::move(handler);
}

void MainWindow::setSaveFileDialogHandler(std::function<QString(const QString&)> handler)
{
    m_saveFileDialogHandler = std::move(handler);
}

void MainWindow::setAlertSuppressForTesting(bool suppress)
{
    m_suppressAlerts = suppress;
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (maybeSaveCurrentProject(QStringLiteral("退出程序"))) {
        event->accept();
    } else {
        m_outputConsole->appendMessage(QStringLiteral("已取消退出，返回当前工程。"));
        event->ignore();
    }
}

bool MainWindow::maybeSaveCurrentProject(const QString& actionDescription)
{
    if (!m_document.isOpen() || !m_document.isModified()) {
        return true;
    }

    const UnsavedChoice choice = askUnsavedChanges(actionDescription);
    if (choice == UnsavedChoice::Save) {
        return saveProject();
    }
    if (choice == UnsavedChoice::Discard) {
        m_outputConsole->appendMessage(
            QStringLiteral("用户选择不保存工程“%1”的未保存修改。").arg(m_document.displayName()),
            OutputConsole::Level::Warning);
        return true;
    }
    return false;
}

MainWindow::UnsavedChoice MainWindow::askUnsavedChanges(const QString& actionDescription)
{
    if (m_unsavedPromptHandler) {
        return m_unsavedPromptHandler(actionDescription);
    }

    QMessageBox msgBox(this);
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setWindowTitle(QStringLiteral("未保存的修改"));
    msgBox.setText(QStringLiteral("工程“%1”存在未保存的修改。").arg(m_document.displayName()));
    msgBox.setInformativeText(
        QStringLiteral("在%1之前，是否先保存当前工程？").arg(actionDescription));

    QPushButton* btnSave = msgBox.addButton(QStringLiteral("保存(&S)"), QMessageBox::AcceptRole);
    QPushButton* btnDiscard = msgBox.addButton(QStringLiteral("不保存(&D)"), QMessageBox::DestructiveRole);
    QPushButton* btnCancel = msgBox.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    msgBox.setDefaultButton(btnSave);

    msgBox.exec();
    if (msgBox.clickedButton() == btnSave) {
        return UnsavedChoice::Save;
    }
    if (msgBox.clickedButton() == btnDiscard) {
        return UnsavedChoice::Discard;
    }
    Q_UNUSED(btnCancel);
    return UnsavedChoice::Cancel;
}

void MainWindow::showErrorAlert(const QString& title, const QString& message)
{
    if (m_suppressAlerts) {
        return;
    }
    QMessageBox::warning(this, title, message);
}

void MainWindow::refreshUiState()
{
    const ProjectSummary summary = m_document.summary();

    m_projectTree->updateFromSummary(summary);
    m_propertyPanel->loadFromSummary(summary);
    m_centralWorkspace->updateFromSummary(summary);

    const bool open = summary.isOpen;
    m_actSave->setEnabled(open);
    m_actSaveAs->setEnabled(open);
    m_actCloseProject->setEnabled(open);
    m_actMarkModified->setEnabled(open);
    m_actModelGeometry->setEnabled(open);
    m_actModelMaterial->setEnabled(open);
    m_actModelSupports->setEnabled(open);
    m_actModelLoadCases->setEnabled(open);
    m_actValidateModel->setEnabled(open);
    m_actRunSolve->setEnabled(open);
    m_actExportCsv->setEnabled(open);
    m_actExportReport->setEnabled(open);

    updateWindowTitle();

    if (!open) {
        m_statusProjectLabel->setText(QStringLiteral("当前工程：无"));
    } else {
        const QString pathText = summary.filePath.isEmpty()
                                     ? QStringLiteral("（尚未保存到磁盘）")
                                     : summary.filePath;
        const QString dirtyTag = summary.isModified ? QStringLiteral(" [未保存]") : QString();
        m_statusProjectLabel->setText(
            QStringLiteral("当前工程：%1%2 ｜ %3").arg(summary.displayName, dirtyTag, pathText));
    }
}

void MainWindow::updateWindowTitle()
{
    if (!m_document.isOpen()) {
        setWindowModified(false);
        setWindowTitle(QStringLiteral("%1 - 梁桥受力分析软件").arg(kAppName));
        return;
    }

    setWindowModified(m_document.isModified());
    const QString dirtyStar = m_document.isModified() ? QStringLiteral("*") : QString();
    setWindowTitle(QStringLiteral("%1%2 - %3").arg(m_document.displayName(), dirtyStar, kAppName));
}

void MainWindow::logReservedFeature(const QString& featureName, const QString& detail)
{
    m_outputConsole->appendMessage(
        QStringLiteral("触发预留入口【%1】：%2").arg(featureName, detail));
    statusBar()->showMessage(QStringLiteral("【%1】功能入口已预留").arg(featureName), 3000);
}

QString MainWindow::ensureBridgeJsonSuffix(const QString& filePath)
{
    if (filePath.endsWith(QStringLiteral(".bridge.json"), Qt::CaseInsensitive) ||
        filePath.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive)) {
        return filePath;
    }
    return filePath + QStringLiteral(".bridge.json");
}

void MainWindow::onTreeObjectSelected(const QString& categoryKey, const QString& displayText)
{
    if (categoryKey == QStringLiteral("empty")) {
        return;
    }
    m_outputConsole->appendMessage(QStringLiteral("选中工程对象：%1").arg(displayText));
    if (categoryKey == QStringLiteral("results")) {
        m_centralWorkspace->showTab(CentralWorkspace::ResultViewTab);
    } else {
        m_centralWorkspace->showTab(CentralWorkspace::ModelViewTab);
        m_propertyPanel->focusCategory(categoryKey);
    }
}

void MainWindow::onApplyPropertiesRequested(const BasicProperties& props)
{
    QString err;
    if (!m_document.applyBasicProperties(props, &err)) {
        m_propertyPanel->showValidationMessage(err, true);
        m_outputConsole->appendMessage(
            QStringLiteral("属性校验失败（原工程已保留）：%1").arg(err),
            OutputConsole::Level::Error);
        return;
    }

    refreshUiState();
    m_propertyPanel->showValidationMessage(
        QStringLiteral("参数已应用（模型版本 v%1，旧结果已标记过期）。").arg(m_document.modelVersion()),
        false);
    m_outputConsole->appendMessage(
        QStringLiteral("已应用属性修改至工程“%1”（模型版本更新为 v%2，请记得保存）。")
            .arg(m_document.displayName())
            .arg(m_document.modelVersion()));
}

void MainWindow::onPropertyEditCancelled()
{
    m_outputConsole->appendMessage(QStringLiteral("已取消右侧属性栏本次编辑，恢复为当前工程原值。"));
}

void MainWindow::onDockVisibilityChanged(const QString& dockTitle, bool visible)
{
    if (!m_uiReady || !m_outputConsole) {
        return;
    }
    m_outputConsole->appendMessage(
        QStringLiteral("面板“%1”已%2。").arg(dockTitle, visible ? QStringLiteral("显示") : QStringLiteral("隐藏")));
}

void MainWindow::onShowUsageGuide()
{
    const QString text = QStringLiteral(
        "快捷键与基本操作：\n"
        "• Ctrl+N：新建默认梁桥工程\n"
        "• Ctrl+O：打开 .bridge.json 工程文件\n"
        "• Ctrl+S：保存当前工程\n"
        "• Ctrl+Shift+S：工程另存为\n"
        "• Ctrl+W：关闭当前工程（有未保存修改时将弹出保存提示）\n\n"
        "面板操作：\n"
        "• 可拖动左右/底部面板边界调整大小，或通过“视图”菜单显示/隐藏各侧边面板。");
    m_outputConsole->appendMessage(QStringLiteral("查看界面使用说明。"));
    if (!m_suppressAlerts) {
        QMessageBox::information(this, QStringLiteral("界面使用说明"), text);
    }
}

void MainWindow::onShowAbout()
{
    const QString text = QStringLiteral(
        "BeamBridge 梁桥受力分析软件（Qt 主界面框架）\n\n"
        "• 架构分层：Qt Widgets 主界面 / 集成层 BridgeService / 求解内核 BridgeCore\n"
        "• 工程文件格式：.bridge.json（Schema BeamBridge/1.0）\n"
        "• 单位约定：输入 m、GPa、kg/m³、kN、kN/m；输出 mm、kN·m、kN、MPa\n"
        "• 说明：本软件用于教学与算法验证，不能据此判定实际桥梁整体安全。");
    m_outputConsole->appendMessage(QStringLiteral("查看“关于 BeamBridge”信息。"));
    if (!m_suppressAlerts) {
        QMessageBox::about(this, QStringLiteral("关于 BeamBridge"), text);
    }
}

} // namespace BridgeUI
