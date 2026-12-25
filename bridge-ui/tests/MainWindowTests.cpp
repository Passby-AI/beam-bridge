#include <QtTest/QtTest>

#include "MainWindow.h"
#include "widgets/CentralWorkspace.h"
#include "widgets/OutputConsole.h"
#include "widgets/ProjectTreeWidget.h"
#include "widgets/PropertyPanel.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QTemporaryDir>

using namespace BridgeUI;

class MainWindowTests : public QObject {
    Q_OBJECT

private slots:
    void testMenuBarAndFileShortcuts();
    void testDockPanelsVisibilityAndResize();
    void testNewEditSaveReopenRoundTrip();
    void testInvalidFilePreservesCurrentProject();
    void testUnsavedChangesPromptOnCloseProjectAndWindow();
    void testOutputConsoleLogsBasicOperations();
};

void MainWindowTests::testMenuBarAndFileShortcuts()
{
    MainWindow win;
    win.setAlertSuppressForTesting(true);

    const QList<QAction*> topActions = win.menuBar()->actions();
    QStringList menuTitles;
    for (QAction* act : topActions) {
        menuTitles.append(act->text());
    }

    QCOMPARE(menuTitles.size(), 7);
    QVERIFY(menuTitles.at(0).contains(QStringLiteral("文件")));
    QVERIFY(menuTitles.at(1).contains(QStringLiteral("编辑")));
    QVERIFY(menuTitles.at(2).contains(QStringLiteral("视图")));
    QVERIFY(menuTitles.at(3).contains(QStringLiteral("建模")));
    QVERIFY(menuTitles.at(4).contains(QStringLiteral("分析")));
    QVERIFY(menuTitles.at(5).contains(QStringLiteral("结果")));
    QVERIFY(menuTitles.at(6).contains(QStringLiteral("帮助")));

    QCOMPARE(win.actionNew()->shortcut(), QKeySequence(QKeySequence::New));
    QCOMPARE(win.actionOpen()->shortcut(), QKeySequence(QKeySequence::Open));
    QCOMPARE(win.actionSave()->shortcut(), QKeySequence(QKeySequence::Save));
    QCOMPARE(win.actionSaveAs()->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    QVERIFY(win.actionCloseProject() != nullptr);
}

void MainWindowTests::testDockPanelsVisibilityAndResize()
{
    MainWindow win;
    win.setAlertSuppressForTesting(true);
    win.show();
    QTest::qWait(20);

    QVERIFY(win.leftDock() != nullptr);
    QVERIFY(win.rightDock() != nullptr);
    QVERIFY(win.bottomDock() != nullptr);

    const auto expectedFeatures = QDockWidget::DockWidgetClosable |
                                  QDockWidget::DockWidgetMovable |
                                  QDockWidget::DockWidgetFloatable;
    QCOMPARE(win.leftDock()->features() & expectedFeatures, expectedFeatures);
    QCOMPARE(win.rightDock()->features() & expectedFeatures, expectedFeatures);
    QCOMPARE(win.bottomDock()->features() & expectedFeatures, expectedFeatures);

    // 隐藏与重新显示
    win.leftDock()->toggleViewAction()->trigger();
    QVERIFY(!win.leftDock()->isVisible());
    win.rightDock()->toggleViewAction()->trigger();
    QVERIFY(!win.rightDock()->isVisible());
    win.bottomDock()->toggleViewAction()->trigger();
    QVERIFY(!win.bottomDock()->isVisible());

    win.resetDefaultLayout();
    QVERIFY(win.leftDock()->isVisible());
    QVERIFY(win.rightDock()->isVisible());
    QVERIFY(win.bottomDock()->isVisible());

    // 调整面板尺寸
    win.resizeDocks({win.leftDock(), win.rightDock()}, {280, 340}, Qt::Horizontal);
    win.resizeDocks({win.bottomDock()}, {200}, Qt::Vertical);
    QTest::qWait(20);
    QVERIFY(win.leftDock()->width() >= 220);
    QVERIFY(win.rightDock()->width() >= 260);
    QVERIFY(win.bottomDock()->height() >= 130);
}

void MainWindowTests::testNewEditSaveReopenRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString savePath = tempDir.filePath(QStringLiteral("test_beam.bridge.json"));

    MainWindow win;
    win.setAlertSuppressForTesting(true);
    QVERIFY(win.windowTitle().contains(QStringLiteral("BeamBridge")));
    QVERIFY(!win.document().isOpen());

    // 1. 新建工程
    QVERIFY(win.newProject());
    QVERIFY(win.document().isOpen());
    QVERIFY(!win.document().isModified());
    QVERIFY(win.windowTitle().contains(QStringLiteral("未命名梁桥工程")));
    QVERIFY(!win.windowTitle().contains(QStringLiteral("*")));

    // 2. 编辑后点击取消：应恢复原值且不标脏
    BasicProperties draft = win.propertyPanel()->draftProperties();
    draft.primarySpanM = 15.0;
    win.propertyPanel()->setDraftProperties(draft);
    win.propertyPanel()->triggerCancel();
    QCOMPARE(win.document().summary().props.primarySpanM, 10.0);
    QVERIFY(!win.document().isModified());

    // 3. 输入非法参数 E=0：应拒绝并保留原工程
    draft = win.propertyPanel()->draftProperties();
    draft.modulusGPa = 0.0;
    win.propertyPanel()->setDraftProperties(draft);
    win.propertyPanel()->triggerApply();
    QCOMPARE(win.document().summary().props.modulusGPa, 30.0);
    QVERIFY(!win.document().isModified());
    QVERIFY(win.outputConsole()->plainText().contains(QStringLiteral("[E002]")));

    // 4. 输入合法参数并应用：标脏、标题出现 *、单跨右支座同步
    draft = win.propertyPanel()->draftProperties();
    draft.title = QStringLiteral("简支梁测试");
    draft.primarySpanM = 12.0;
    draft.modulusGPa = 35.0;
    win.propertyPanel()->setDraftProperties(draft);
    win.propertyPanel()->triggerApply();

    QVERIFY(win.document().isModified());
    QVERIFY(win.windowTitle().contains(QStringLiteral("简支梁测试*")));
    const ProjectSummary afterApply = win.document().summary();
    QCOMPARE(afterApply.props.primarySpanM, 12.0);
    QCOMPARE(afterApply.props.modulusGPa, 35.0);
    QCOMPARE(afterApply.supports.size(), 2);
    QCOMPARE(afterApply.supports.at(1).xM, 12.0);

    // 5. 另存为并清除脏标记
    win.setSaveFileDialogHandler([&](const QString&) { return savePath; });
    QVERIFY(win.saveProjectAs());
    QVERIFY(!win.document().isModified());
    QCOMPARE(win.document().filePath(), savePath);
    QVERIFY(win.windowTitle().contains(QStringLiteral("test_beam")));
    QVERIFY(!win.windowTitle().contains(QStringLiteral("*")));
    QVERIFY(QFile::exists(savePath));

    // 6. 关闭并重新打开，验证往返一致
    QVERIFY(win.closeCurrentProject());
    QVERIFY(!win.document().isOpen());
    QCOMPARE(win.windowTitle(), QStringLiteral("BeamBridge - 梁桥受力分析软件"));

    win.setOpenFileDialogHandler([&]() { return savePath; });
    QVERIFY(win.openProject());
    QVERIFY(win.document().isOpen());
    QVERIFY(!win.document().isModified());
    QCOMPARE(win.document().summary().schema, QStringLiteral("BeamBridge/1.0"));
    QCOMPARE(win.document().summary().props.primarySpanM, 12.0);
    QCOMPARE(win.document().summary().props.modulusGPa, 35.0);
    QCOMPARE(win.document().summary().supports.at(1).xM, 12.0);
}

void MainWindowTests::testInvalidFilePreservesCurrentProject()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString brokenJson = tempDir.filePath(QStringLiteral("broken.bridge.json"));
    {
        QFile f(brokenJson);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("{ invalid json");
    }

    const QString badSchema = tempDir.filePath(QStringLiteral("bad_schema.bridge.json"));
    {
        QFile f(badSchema);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("{\"schema\": \"BeamBridge/9.9\", \"spans_m\": [10.0]}");
    }

    const QString legacySchema = tempDir.filePath(QStringLiteral("legacy_schema.bridge.json"));
    {
        QFile f(legacySchema);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("{\"schema\": \"BridgeCAE/1.0\", \"spans_m\": [10.0]}");
    }

    MainWindow win;
    win.setAlertSuppressForTesting(true);
    QVERIFY(win.newProject());
    const QString originalName = win.document().displayName();

    QVERIFY(!win.openProjectFile(brokenJson));
    QVERIFY(win.document().isOpen());
    QCOMPARE(win.document().displayName(), originalName);
    QVERIFY(win.outputConsole()->plainText().contains(QStringLiteral("[E006]")));

    QVERIFY(!win.openProjectFile(badSchema));
    QVERIFY(win.document().isOpen());
    QCOMPARE(win.document().displayName(), originalName);

    QVERIFY(!win.openProjectFile(legacySchema));
    QVERIFY(win.document().isOpen());
    QCOMPARE(win.document().displayName(), originalName);
}

void MainWindowTests::testUnsavedChangesPromptOnCloseProjectAndWindow()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString autoSavePath = tempDir.filePath(QStringLiteral("prompt_saved.bridge.json"));

    MainWindow win;
    win.setAlertSuppressForTesting(true);
    QVERIFY(win.newProject());

    // 制造未保存修改
    BasicProperties draft = win.propertyPanel()->draftProperties();
    draft.primarySpanM = 11.0;
    win.propertyPanel()->setDraftProperties(draft);
    win.propertyPanel()->triggerApply();
    QVERIFY(win.document().isModified());

    // 1. 关闭当前工程 -> 选择“取消”：工程保持打开且仍为修改态
    int promptCount = 0;
    win.setUnsavedPromptHandler([&](const QString&) {
        ++promptCount;
        return MainWindow::UnsavedChoice::Cancel;
    });
    QVERIFY(!win.closeCurrentProject());
    QCOMPARE(promptCount, 1);
    QVERIFY(win.document().isOpen());
    QVERIFY(win.document().isModified());

    // 2. 关闭当前工程 -> 选择“保存”：保存文件并成功关闭
    win.setSaveFileDialogHandler([&](const QString&) { return autoSavePath; });
    win.setUnsavedPromptHandler([&](const QString&) {
        ++promptCount;
        return MainWindow::UnsavedChoice::Save;
    });
    QVERIFY(win.closeCurrentProject());
    QCOMPARE(promptCount, 2);
    QVERIFY(!win.document().isOpen());
    QVERIFY(QFile::exists(autoSavePath));

    // 3. 重新打开并修改 -> 窗口关闭事件 closeEvent 选择“取消”：窗口不关闭
    QVERIFY(win.openProjectFile(autoSavePath));
    win.mutableDocument().markModified();

    win.setUnsavedPromptHandler([&](const QString&) {
        ++promptCount;
        return MainWindow::UnsavedChoice::Cancel;
    });
    QCloseEvent cancelEvent;
    QCoreApplication::sendEvent(&win, &cancelEvent);
    QCOMPARE(promptCount, 3);
    QVERIFY(!cancelEvent.isAccepted());

    // 4. 窗口关闭事件 closeEvent 选择“不保存”：窗口接受关闭
    win.setUnsavedPromptHandler([&](const QString&) {
        ++promptCount;
        return MainWindow::UnsavedChoice::Discard;
    });
    QCloseEvent discardEvent;
    QCoreApplication::sendEvent(&win, &discardEvent);
    QCOMPARE(promptCount, 4);
    QVERIFY(discardEvent.isAccepted());
}

void MainWindowTests::testOutputConsoleLogsBasicOperations()
{
    MainWindow win;
    win.setAlertSuppressForTesting(true);
    win.show();

    QVERIFY(win.outputConsole()->plainText().contains(QStringLiteral("启动完成")));

    QVERIFY(win.newProject());
    QVERIFY(win.outputConsole()->plainText().contains(QStringLiteral("已新建工程")));

    win.leftDock()->hide();
    QVERIFY(win.outputConsole()->plainText().contains(QStringLiteral("已隐藏")));

    QVERIFY(win.closeCurrentProject());
    QVERIFY(win.outputConsole()->plainText().contains(QStringLiteral("已关闭工程")));
}

QTEST_MAIN(MainWindowTests)
#include "MainWindowTests.moc"
